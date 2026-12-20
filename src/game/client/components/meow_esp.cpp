#include "meow_esp.h"

#include "hud.h"
#include "meow.h"
#include "meow_minimap.h"

#include <base/str.h>

#include <engine/graphics.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/collision.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
	const ColorRGBA INK(0.026f, 0.036f, 0.105f);
	const ColorRGBA WHITE(0.97f, 0.98f, 1);
	const ColorRGBA MINT = Meow::MAP_REACH;
	const ColorRGBA GOLD = Meow::MAP_BLOCKED;
	const ColorRGBA ROSE = Meow::MAP_FAR;
	const ColorRGBA SKY(0.32f, 0.82f, 1.0f);
	const ColorRGBA GRAY = Meow::MAP_DISABLED;

	// Draw all guides in one untextured quad batch. Coordinates are in UI units.
	class COverlay
	{
		IGraphics *m_pG;
		float m_Opacity;
		vec2 m_Focus;
		float m_Clearance;

	public:
		explicit COverlay(IGraphics *pG, vec2 Focus = vec2(0, 0), float Clearance = 0) :
			m_pG(pG),
			m_Opacity(g_Config.m_MeowEspOpacity / 100.0f),
			m_Focus(Focus),
			m_Clearance(Clearance)
		{
			pG->TextureClear();
			pG->QuadsBegin();
		}
		~COverlay() { m_pG->QuadsEnd(); }

		void Quad(vec2 A, vec2 B, vec2 C, vec2 D, ColorRGBA Color)
		{
			Color.a *= m_Opacity;
			m_pG->SetColor(Color);
			IGraphics::CFreeformItem Item(A, B, C, D);
			m_pG->QuadsDrawFreeform(&Item, 1);
		}

		void Dot(vec2 P, float Radius, ColorRGBA Color)
		{
			Color.a *= m_Opacity;
			m_pG->SetColor(Color);
			m_pG->DrawCircle(P.x, P.y, Radius, 20);
		}

		void Line(vec2 From, vec2 To, float Width, ColorRGBA Color)
		{
			const vec2 D = normalize(To - From);
			const vec2 N = vec2(-D.y, D.x) * (Width * 0.5f);
			Quad(From - N, From + N, To - N, To + N, Color);
		}

		bool CoversTarget(vec2 P) const
		{
			return m_Clearance > 0 && distance(P, m_Focus) < m_Clearance;
		}

		// Interrupt the guides at the selected tee so its face stays visible.
		void Guide(vec2 A, vec2 B, float Width, ColorRGBA Color)
		{
			vec2 Nearest;
			if(m_Clearance > 0 && closest_point_on_line(A, B, m_Focus, Nearest) && CoversTarget(Nearest))
			{
				const vec2 D = normalize(B - A);
				if(distance(A, Nearest) > m_Clearance)
					Line(A, Nearest - D * m_Clearance, Width, Color);
				if(distance(B, Nearest) > m_Clearance)
					Line(Nearest + D * m_Clearance, B, Width, Color);
			}
			else
				Line(A, B, Width, Color);
		}

		void Impact(vec2 At)
		{
			for(int i = 0; i < 4; ++i)
			{
				const vec2 A = At + direction(i * pi / 2) * 6;
				const vec2 B = At + direction((i + 1) * pi / 2) * 6;
				Line(A, B, 3.6f, INK);
				Line(A, B, 1.7f, WHITE);
			}
			Dot(At, 2, SKY);
		}

		void Arc(vec2 Center, float Radius, float Width, ColorRGBA Color, float Start = 0, float Span = 2 * pi)
		{
			if(Radius < Width)
				return;
			const int Segments = std::clamp((int)(Radius * Span * 0.21f), 12, 240);
			vec2 A = direction(Start);
			for(int i = 1; i <= Segments; ++i)
			{
				const vec2 B = direction(Start + Span * i / Segments);
				Quad(Center + A * (Radius - Width), Center + A * Radius, Center + B * (Radius - Width), Center + B * Radius, Color);
				A = B;
			}
		}

		void Tracer(vec2 From, vec2 To, float Gap, ColorRGBA Color, bool Locked = false)
		{
			if(distance(From, To) <= Gap * 2)
				return;
			const vec2 D = normalize(To - From);
			const vec2 N = vec2(-D.y, D.x) * (Locked ? 0.95f : 0.65f);
			const vec2 A = From + D * Gap;
			const vec2 B = To - D * Gap;
			const auto Low = Color.WithAlpha(0.08f * m_Opacity);
			const auto High = Color.WithAlpha((Locked ? 0.95f : 0.65f) * m_Opacity);
			m_pG->SetColor4(Low, Low, High, High);
			IGraphics::CFreeformItem Item(A - N, A + N, B - N, B + N);
			m_pG->QuadsDrawFreeform(&Item, 1);
		}

		void Frame(vec2 At, float Size, ColorRGBA Color, bool Locked = false)
		{
			const float Arm = std::min(Size * 0.52f, 13.0f);
			const float Cut = Arm * 0.35f;
			for(int X : {-1, 1})
				for(int Y : {-1, 1})
				{
					const vec2 Corner = At + vec2(X, Y) * Size;
					const vec2 H = Corner - vec2(X * Cut, 0);
					const vec2 V = Corner - vec2(0, Y * Cut);
					for(bool Shadow : {true, false})
					{
						const ColorRGBA Tint = Shadow ? INK.WithAlpha(0.76f) : Color;
						const float Width = (Locked ? 2.2f : 1.6f) + (Shadow ? 1.6f : 0);
						Line(Corner - vec2(X * Arm, 0), H, Width, Tint);
						Line(H, V, Width, Tint);
						Line(V, Corner - vec2(0, Y * Arm), Width, Tint);
					}
				}
			if(Locked)
				for(float X : {-1.0f, 1.0f})
				{
					const vec2 P = At + vec2(X * (Size + 3), 0);
					Quad(P, P + vec2(5 * X, -4), P, P + vec2(5 * X, 4), WHITE);
				}
		}

		void Arrow(vec2 At, vec2 D, ColorRGBA Color)
		{
			const vec2 N(-D.y, D.x);
			Dot(At, 11, INK.WithAlpha(0.86f));
			Arc(At, 11.5f, 1.6f, Color, angle(D) - 1.15f, 2.3f);
			Line(At - D * 3 + N * 5, At + D * 3, 2.3f, Color);
			Line(At - D * 3 - N * 5, At + D * 3, 2.3f, Color);
		}

		void Reticle(vec2 At, ColorRGBA Color)
		{
			Dot(At, 5.5f, INK.WithAlpha(0.82f));
			Arc(At, 5.5f, 1.5f, Color);
			Dot(At, 1.6f, WHITE);
		}

		void Cone(vec2 Center, vec2 Aim, float Radius)
		{
			const float Half = g_Config.m_MeowAimAngle * pi / 180.0f;
			const float Start = angle(Aim) - Half;
			vec2 Prev = Center + direction(Start) * Radius;
			const ColorRGBA Accent = Meow::Accent();
			Line(Center, Prev, 1, Accent.WithAlpha(0.35f));
			for(int i = 1; i <= 80; ++i)
			{
				const vec2 Next = Center + direction(Start + (2 * Half * i / 80)) * Radius;
				Quad(Center, Center, Prev, Next, Accent.WithAlpha(0.045f));
				Line(Prev, Next, 1.2f, Accent.WithAlpha(0.50f));
				Prev = Next;
			}
			Line(Center, Prev, 1, Accent.WithAlpha(0.35f));
		}

		void Hook(vec2 Origin, float Range, vec2 End, bool Blocked)
		{
			const vec2 Aim = normalize(End - Origin);
			const auto Color = Blocked ? GOLD : MINT;
			Arc(Origin, Range, 1.8f, INK.WithAlpha(0.40f));
			Arc(Origin, Range, 1.1f, MINT.WithAlpha(0.44f));
			Arc(Origin, Range, 2.0f, Color, angle(Aim) - 0.22f, 0.44f);
			for(int i = 0; i < 32; ++i)
			{
				const vec2 D = direction(pi * i / 16);
				const bool Major = i % 4 == 0;
				Line(Origin + D * (Range - (Major ? 6 : 3)), Origin + D * Range, Major ? 1.6f : 1.0f, MINT.WithAlpha(Major ? 0.90f : 0.48f));
			}
			if(distance(Origin, End) > 20)
			{
				const vec2 Start = Origin + Aim * 15;
				Guide(Start, End, 2.6f, INK.WithAlpha(0.47f));
				Guide(Start, End, 1.2f, Color.WithAlpha(0.86f));
			}
			Reticle(End, Color);
		}

		void Hammer(vec2 Center, float Radius, bool Contact)
		{
			const ColorRGBA Color = Contact ? MINT : GOLD;
			if(Contact)
				Dot(Center, Radius, Color.WithAlpha(0.15f));
			Arc(Center, Radius, 2.4f, INK.WithAlpha(0.42f));
			Arc(Center, Radius, 1.3f, Color.WithAlpha(Contact ? 1.0f : 0.70f));
		}
	};

	struct CTee
	{
		int m_Id;
		float m_Distance;
		vec2 m_Delta;
		vec2 m_Pos;
		ColorRGBA m_Color;
		bool m_Frozen;
		bool m_Onscreen;
	};

	// Stop at the first surface. Teleports and bounces require a new path.
	void DrawWeapon(COverlay &Draw, CCollision *pCollision, vec2 World, vec2 Screen, vec2 Aim, float Scale, int Weapon, const CTuningParams &Tune, bool Vanilla)
	{
		if(Weapon == WEAPON_LASER || (Weapon == WEAPON_SHOTGUN && !Vanilla))
		{
			vec2 Hit;
			int Tele = 0;
			const float Reach = std::clamp<float>(Tune.m_LaserReach, 0, 8192);
			pCollision->IntersectLineTeleWeapon(World, World + Aim * Reach, &Hit, nullptr, &Tele);
			const vec2 End = Screen + (Hit - World) * Scale;
			Draw.Guide(Screen, End, 1.5f, SKY);
			Draw.Reticle(End, SKY);
			return;
		}
		const auto Path = Meow::ProjectilePath(Weapon, Tune, Vanilla);
		if(!Path || Path->m_Speed <= 0)
			return;

		Path->Trace(World, Aim, Path->m_Lifetime, [&](vec2 Prev, vec2 Next, int Step) {
			vec2 Hit;
			int Tele = 0;
			const bool Blocked = pCollision->IntersectLineTeleWeapon(Prev, Next, &Hit, nullptr, &Tele) != 0;
			const vec2 At = Screen + (Hit - World) * Scale;
			if(Blocked || Step == Path->Steps())
				Draw.Reticle(At, SKY);
			else if(!Draw.CoversTarget(At))
			{
				Draw.Dot(At, 2.2f, INK.WithAlpha(0.5f));
				Draw.Dot(At, 1.4f, SKY);
			}
			return !Blocked;
		});
	}

	void Label(IGraphics *pG, ITextRender *pText, Meow::CLabelLayout &Layout, vec2 Anchor, ColorRGBA Color, const char *pValue, const char *pStatus = "", float Fraction = -1)
	{
		const float Alpha = g_Config.m_MeowEspOpacity / 100.0f;
		const float StatusWidth = *pStatus ? pText->TextWidth(9.0f, pStatus) + 6 : 0;
		const auto Rect = Layout.Place(Anchor, pText->TextWidth(10.5f, pValue) + StatusWidth + 22, Fraction >= 0 ? 21 : 18);
		if(!Rect)
			return;
		const auto &[X, Y, W, H] = *Rect;
		pG->DrawRect(X, Y, W, H, INK.WithAlpha(0.93f * Alpha), IGraphics::CORNER_ALL, 6);
		pG->DrawRect(X + 5, Y + 6.5f, 5, 5, Color.WithAlpha(Alpha), IGraphics::CORNER_ALL, 2.5f);
		if(Fraction >= 0)
		{
			pG->DrawRect(X + 6, Y + H - 4, W - 12, 1.6f, WHITE.WithAlpha(0.18f * Alpha), IGraphics::CORNER_ALL, 0.8f);
			pG->DrawRect(X + 6, Y + H - 4, (W - 12) * std::clamp(Fraction, 0.0f, 1.0f), 1.6f, Color.WithAlpha(Alpha), IGraphics::CORNER_ALL, 0.8f);
		}
		if(*pStatus)
		{
			pText->TextColor(Color.WithAlpha(Alpha));
			pText->Text(X + 14, Y + 4.5f, 9.0f, pStatus);
		}
		pText->TextColor(WHITE.WithAlpha(Alpha));
		pText->Text(X + 14 + StatusWidth, Y + 3.5f, 10.5f, pValue);
		pText->TextColor(pText->DefaultTextColor());
	}
}

void Meow::DrawEspPreview(IGraphics *pG, ITextRender *pText, const CUIRect &Area, vec2 Aim)
{
	const vec2 Center = Area.Center();
	const float R = std::min(Area.h * 0.37f, Area.w * 0.24f);
	const vec2 A = Center + vec2(0.65f, -0.52f) * R;
	const vec2 B = Center + vec2(-1.32f, 0.54f) * R;
	{
		COverlay Draw(pG);
		for(float X = Center.x - 12 * 20; X < Area.x + Area.w; X += 20)
			Draw.Line(vec2(X, Area.y), vec2(X, Area.y + Area.h), 0.75f, WHITE.WithAlpha(0.05f));
		for(float Y = Center.y - 6 * 20; Y < Area.y + Area.h; Y += 20)
			Draw.Line(vec2(Area.x, Y), vec2(Area.x + Area.w, Y), 0.75f, WHITE.WithAlpha(0.05f));
		if(g_Config.m_MeowEspCone)
			Draw.Cone(Center, Aim, R * 1.2f);
		if(g_Config.m_MeowEspHook)
			Draw.Hook(Center, R, Center + Aim * R, false);
		if(g_Config.m_MeowEspHammer)
			Draw.Hammer(Center + Aim * 10, 20, false);
		if(g_Config.m_MeowEspWeapon)
		{
			for(int i = 2; i < 13; ++i)
				Draw.Dot(Center + Aim * (i * 11.0f) + vec2(0, i * i * 0.38f), 1.6f, SKY);
			Draw.Reticle(Center + Aim * 143 + vec2(0, 64.22f), SKY);
		}
		if(g_Config.m_MeowEspTracers)
		{
			Draw.Tracer(Center, A, 16, MINT);
			Draw.Tracer(Center, B, 16, ROSE);
		}
		if(g_Config.m_MeowEspBoxes)
		{
			Draw.Frame(A, 15, MINT);
			Draw.Frame(B, 15, ROSE);
		}
		for(vec2 P : {A, B})
		{
			const ColorRGBA Tint = P == A ? MINT : ROSE;
			for(float X : {-5.0f, 5.0f})
			{
				Draw.Dot(P + vec2(X, 7), 5, INK);
				Draw.Dot(P + vec2(X, 7), 3.5f, Tint);
			}
			Draw.Dot(P, 11, INK);
			Draw.Dot(P, 9.5f, Tint);
			const vec2 Look = normalize(Center - P);
			for(float X : {-2.6f, 2.6f})
			{
				const vec2 Eye = P + vec2(X, -2) + Look * 3;
				Draw.Dot(Eye, 3.3f, WHITE);
				Draw.Dot(Eye + Look, 1.5f, INK);
			}
		}
		if(g_Config.m_MeowEspArrows)
			Draw.Arrow(vec2(Area.x + Area.w - 19, Center.y - 12), vec2(1, 0), ROSE);
	}
	CLabelLayout Layout(Area);
	if(g_Config.m_MeowEspTags)
	{
		Label(pG, pText, Layout, A - vec2(0, 39), MINT, "9.9 tiles");
		Label(pG, pText, Layout, B + vec2(0, 19), ROSE, "16.9 tiles");
	}
	if(g_Config.m_MeowEspHook)
		Label(pG, pText, Layout, Center + vec2(0, R + 2), MINT, "11.9 tiles", "HOOK", 1);
}

void CHud::RenderMeowEsp()
{
	const int LocalId = GameClient()->m_Snap.m_LocalClientId;
	if(LocalId < 0 || GameClient()->m_Menus.IsActive() || GameClient()->m_Scoreboard.IsActive())
		return;

	const auto &Local = GameClient()->m_aClients[LocalId];
	const vec2 World = Local.m_RenderPos;
	const auto &Tune = GameClient()->m_aTuning[g_Config.m_ClDummy];
	const vec2 Camera = GameClient()->m_Camera.m_Center;
	const CScreenRect View = Graphics()->MapScreenToWorld(Camera.x, Camera.y, 100, 100, 100, 0, 0, Graphics()->ScreenAspect(), GameClient()->m_Camera.m_Zoom);
	const CUIRect Screen = *Ui()->Screen();
	const float Scale = Screen.w / View.Width();
	const vec2 Pos = (World - View.m_TopLeft) * Scale;
	const vec2 Cursor = GameClient()->m_Controls.m_aMousePos[g_Config.m_ClDummy];
	const vec2 Manual = length(Cursor) > 0.01f ? normalize(Cursor) : vec2(1, 0);
	const vec2 Aim = GameClient()->m_Controls.MeowTarget() >= 0 ? GameClient()->m_Controls.MeowAimDirection() : Manual;
	const float HookRange = std::clamp<float>(Tune.m_HookLength, 0, 8192);
	const bool PlayerHook = Tune.m_PlayerHooking && !Local.m_HookHitDisabled && HookRange >= Meow::HOOK_START;
	const bool Esp = g_Config.m_MeowEsp;
	const bool Minimap = g_Config.m_MeowMinimap || (Esp && g_Config.m_MeowEspRadar);
	const auto &Controls = GameClient()->m_Controls;
	const bool Hammer = Esp && g_Config.m_MeowEspHammer && !Local.m_HammerHitDisabled;
	const float Box = std::max(9.0f, 27.0f * Scale);
	const int Marked = Esp && g_Config.m_MeowAimMarker ? Controls.MeowTarget() : -1;
	const int StickyId = Esp && g_Config.m_MeowAimMarker ? Controls.StickyTarget() : -1;
	const vec2 Focus = Marked >= 0 ? Pos + (GameClient()->m_aClients[Marked].m_RenderPos - World) * Scale : Pos;
	const vec2 Impact = Pos + (Controls.MeowImpact() - World) * Scale;
	const bool ShowImpact = Marked >= 0 && (g_Config.m_MeowEspWeapon || g_Config.m_MeowEspHook) && distance(Impact, Focus) > Box + 10;
	const vec2 Size = Meow::MinimapSize();
	const CUIRect Map{g_Config.m_MeowMapRight ? Screen.w - Size.x - 16 : 16, 104, Size.x, Size.y};
	std::array<CTee, MAX_CLIENTS> aTees;
	int Count = 0;
	bool Contact = false;
	for(int i = 0; (Esp || Minimap) && i < MAX_CLIENTS; ++i)
	{
		const auto &Player = GameClient()->m_aClients[i];
		if(i == LocalId || !Player.m_Active || !GameClient()->m_Snap.m_aCharacters[i].m_Active)
			continue;
		const vec2 Delta = Player.m_RenderPos - World;
		const bool OtherTeam = GameClient()->IsOtherTeam(i);
		if(Hammer && !OtherTeam && Meow::InHammerArea(Delta, Aim))
			Contact = true;
		const bool Frozen = Player.m_DeepFrozen || Player.m_LiveFrozen || Player.m_FreezeEnd != 0;
		aTees[Count++] = {i, length(Delta), Delta, Pos + Delta * Scale, OtherTeam ? GRAY : ROSE, Frozen, View.Inside(Player.m_RenderPos)};
	}
	const int Limit = std::min(Count, g_Config.m_MeowEspLimit);
	std::partial_sort(aTees.begin(), aTees.begin() + Limit, aTees.begin() + Count, [Marked, StickyId](const CTee &A, const CTee &B) {
		if((A.m_Id == Marked) != (B.m_Id == Marked))
			return A.m_Id == Marked;
		if((A.m_Id == StickyId) != (B.m_Id == StickyId))
			return A.m_Id == StickyId;
		return A.m_Distance == B.m_Distance ? A.m_Id < B.m_Id : A.m_Distance < B.m_Distance;
	});

	bool HookBlocked = false;
	float ClearDistance = HookRange;
	Ui()->MapScreen();
	{
		COverlay Draw(Graphics(), Focus, Marked >= 0 ? Box : 0);
		if(Esp && g_Config.m_MeowEspCone)
			Draw.Cone(Pos, Manual, g_Config.m_MeowAimRange * Scale);
		if(Esp && g_Config.m_MeowEspHook && HookRange >= Meow::HOOK_START)
		{
			vec2 End;
			int Tele = 0;
			HookBlocked = Collision()->IntersectLineTeleHook(World + Aim * Meow::HOOK_START, World + Aim * HookRange, &End, nullptr, &Tele) != 0;
			ClearDistance = distance(World, End);
			Draw.Hook(Pos, HookRange * Scale, Pos + (End - World) * Scale, HookBlocked);
		}
		if(Esp && g_Config.m_MeowEspWeapon)
			DrawWeapon(Draw, Collision(), World, Pos, Aim, Scale, Local.m_RenderCur.m_Weapon, Tune, GameClient()->m_GameInfo.m_PredictVanilla);
		if(ShowImpact)
			Draw.Impact(Impact);
		if(Hammer)
			Draw.Hammer(Pos + Aim * (Meow::HAMMER_OFFSET * Scale), Meow::HAMMER_RADIUS * Scale, Contact);
		if(Controls.GapHeld() && Controls.GapWidth())
		{
			const vec2 Gap = Pos + (Controls.GapCenter() - World) * Scale;
			const float Half = Controls.GapWidth() * 16.0f * Scale;
			const ColorRGBA Color = Controls.GapAligned() ? MINT : SKY;
			for(float Side : {-1.0f, 1.0f})
			{
				const vec2 End = Gap + vec2(Side * Half, 0);
				Draw.Line(End - vec2(0, 7), End + vec2(0, 7), 2, Color);
				Draw.Line(End, End - vec2(Side * std::min(Half, 6.0f), 0), 2, Color);
			}
			if(std::abs(Gap.y - Pos.y) > 24)
				Draw.Line(vec2(Gap.x, Pos.y), Gap, 1.3f, Color.WithAlpha(0.65f));
			Draw.Dot(Gap, 3.5f, INK);
			Draw.Dot(Gap, 2.2f, Color);
		}

		for(int i = 0; i < Limit; ++i)
		{
			auto &Tee = aTees[i];
			const vec2 D = normalize(Tee.m_Delta);
			if(GameClient()->IsOtherTeam(Tee.m_Id) || !PlayerHook)
				Tee.m_Color = GRAY;
			else if(Tee.m_Distance <= HookRange)
			{
				int Tele = 0;
				const vec2 Start = World + D * std::min(Tee.m_Distance, Meow::HOOK_START);
				const bool Blocked = Collision()->IntersectLineTeleHook(Start, World + Tee.m_Delta, nullptr, nullptr, &Tele) != 0;
				Tee.m_Color = Blocked ? GOLD : MINT;
			}
			if(!Esp)
				continue;
			if(Tee.m_Onscreen)
			{
				const bool Locked = Tee.m_Id == Marked;
				if(g_Config.m_MeowEspTracers)
					Draw.Tracer(Pos, Tee.m_Pos, Box, Locked ? WHITE : Tee.m_Color, Locked);
				if(g_Config.m_MeowEspBoxes)
					Draw.Frame(Tee.m_Pos, Box, Tee.m_Color, Locked);
			}
			else if(g_Config.m_MeowEspArrows)
			{
				const vec2 Offset = Tee.m_Pos - Screen.Center();
				const vec2 HalfView(Screen.w / 2 - 22, Screen.h / 2 - 28);
				Draw.Arrow(Screen.Center() + Meow::EdgePosition(Offset, HalfView), normalize(Offset), Tee.m_Color);
			}
		}
	}

	Meow::CLabelLayout Layout(Screen);
	// The weapon cursor is drawn without world zoom, after the HUD.
	const float CursorScale = Scale * GameClient()->m_Camera.m_Zoom;
	const vec2 CursorPos = Screen.Center() + (Controls.m_aTargetPos[g_Config.m_ClDummy] - Camera) * CursorScale;
	const float CursorRadius = 23.0f * CursorScale;
	Layout.Reserve({CursorPos.x - CursorRadius, CursorPos.y - CursorRadius, 2 * CursorRadius, 2 * CursorRadius});
	if(ShowImpact)
		Layout.Reserve({Impact.x - 8, Impact.y - 8, 16, 16});
	if(Minimap)
		Layout.Reserve(Map);
	Layout.Reserve({Pos.x - Box, Pos.y - Box, 2 * Box, 2 * Box});
	if(Esp)
	{
		for(int i = 0; i < Limit; ++i)
			if(aTees[i].m_Onscreen)
				Layout.Reserve({aTees[i].m_Pos.x - Box, aTees[i].m_Pos.y - Box, 2 * Box, 2 * Box});
	}
	if(Controls.GapHeld())
	{
		const char *pHint = !Controls.GapWidth() ? "No gap nearby" : Controls.GapAligned() ? "Centered" : "Aligning";
		const float Offset = Controls.GapWidth() && Controls.GapCenter().y >= World.y ? -Box - 27 : Box + 11;
		Label(Graphics(), TextRender(), Layout, Pos + vec2(0, Offset), !Controls.GapWidth() ? GRAY : Controls.GapAligned() ? MINT : SKY, pHint);
	}
	char aText[160];
	if(Esp && g_Config.m_MeowEspTags)
	{
		for(int i = 0; i < Limit; ++i)
		{
			const auto &Tee = aTees[i];
			if(!Tee.m_Onscreen)
				continue;
			const char *pName = GameClient()->m_aClients[Tee.m_Id].m_aName;
			str_format(aText, sizeof(aText), "%s%s%.1f tiles", g_Config.m_ClNamePlates ? "" : pName, g_Config.m_ClNamePlates ? "" : "   ", Tee.m_Distance / 32.0f);
			const bool Locked = Tee.m_Id == Marked;
			const bool Waiting = Tee.m_Id == StickyId && !Controls.m_aLastData[g_Config.m_ClDummy].m_Hook;
			const char *pStatus = Tee.m_Frozen ? "FROZEN" : "";
			if(Waiting)
				pStatus = Tee.m_Frozen ? "WAITING  FROZEN" : "WAITING";
			else if(Tee.m_Id == StickyId)
				pStatus = Tee.m_Frozen ? "STICKY  FROZEN" : "STICKY";
			else if(Locked)
				pStatus = Tee.m_Frozen ? "LOCK  FROZEN" : "LOCK";
			const float Offset = Tee.m_Pos.y + Box + 26 < Screen.h ? Box + 5 : -Box - 23;
			Label(Graphics(), TextRender(), Layout, Tee.m_Pos + vec2(0, Offset), Waiting ? GOLD : Tee.m_Color, aText, pStatus);
		}
	}
	if(Esp && g_Config.m_MeowEspHook && HookRange >= Meow::HOOK_START)
	{
		if(HookBlocked)
			str_format(aText, sizeof(aText), "%.1f / %.1f tiles", ClearDistance / 32.0f, HookRange / 32.0f);
		else
			str_format(aText, sizeof(aText), "%.1f tiles", HookRange / 32.0f);
		const float Y = Pos.y + HookRange * Scale;
		const vec2 Anchor = Y + 27 < Screen.h ? vec2(Pos.x, Y + 4) : vec2(Screen.Center().x, 60);
		Label(Graphics(), TextRender(), Layout, Anchor, HookBlocked ? GOLD : MINT, aText, "HOOK", ClearDistance / HookRange);
	}
	// Composite last so world labels and guide lines cannot bleed through the map.
	if(Minimap)
	{
		std::array<Meow::CMapMarker, MAX_CLIENTS> aMarkers;
		for(int i = 0; i < Limit; ++i)
			aMarkers[i] = {aTees[i].m_Delta, aTees[i].m_Color, aTees[i].m_Frozen};
		Meow::DrawMinimap(Graphics(), Ui(), Map, Collision(), World, Aim, std::span(aMarkers).first(Limit));
	}
	Graphics()->MapScreenToSize(m_Width, m_Height);
}
