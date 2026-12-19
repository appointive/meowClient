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

	public:
		explicit COverlay(IGraphics *pG) :
			m_pG(pG),
			m_Opacity(g_Config.m_MeowEspOpacity / 100.0f)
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

		void Ring(vec2 Center, float Radius, float Width, ColorRGBA Color, bool Dashed = false)
		{
			if(Radius < Width)
				return;
			const int Segments = std::clamp((int)(Radius * 1.4f), 48, 240);
			vec2 A(1, 0);
			for(int i = 1; i <= Segments; ++i)
			{
				const vec2 B = direction(2 * pi * i / Segments);
				if(!Dashed || i % 4 != 0)
					Quad(Center + A * (Radius - Width), Center + A * Radius, Center + B * (Radius - Width), Center + B * Radius, Color);
				A = B;
			}
		}

		void Frame(vec2 At, float Size, ColorRGBA Color)
		{
			for(int X : {-1, 1})
				for(int Y : {-1, 1})
				{
					const vec2 Corner = At + vec2(X, Y) * Size;
					const vec2 H = Corner - vec2(X * Size * 0.56f, 0);
					const vec2 V = Corner - vec2(0, Y * Size * 0.56f);
					Line(Corner, H, 3.2f, INK.WithAlpha(0.72f));
					Line(Corner, V, 3.2f, INK.WithAlpha(0.72f));
					Line(Corner, H, 1.7f, Color);
					Line(Corner, V, 1.7f, Color);
				}
		}

		void Arrow(vec2 At, vec2 D, ColorRGBA Color)
		{
			const vec2 N(-D.y, D.x);
			Dot(At, 10.0f, INK.WithAlpha(0.84f));
			Quad(At + D * 7, At - D * 5 + N * 5, At - D * 5 - N * 5, At - D * 2, Color);
		}

		void Cone(vec2 Center, vec2 Aim, float Radius)
		{
			const float Half = g_Config.m_MeowAimAngle * pi / 180.0f;
			const float Start = angle(Aim) - Half;
			vec2 Prev = Center + direction(Start) * Radius;
			const ColorRGBA Accent = Meow::Accent();
			Line(Center, Prev, 1, Accent.WithAlpha(0.64f));
			for(int i = 1; i <= 80; ++i)
			{
				const vec2 Next = Center + direction(Start + (2 * Half * i / 80)) * Radius;
				Quad(Center, Center, Prev, Next, Accent.WithAlpha(0.10f));
				Line(Prev, Next, 1.2f, Accent.WithAlpha(0.72f));
				Prev = Next;
			}
			Line(Center, Prev, 1, Accent.WithAlpha(0.64f));
		}

		void Hook(vec2 Origin, float Range, vec2 End, bool Blocked)
		{
			Ring(Origin, Range, 2.7f, INK.WithAlpha(0.55f), true);
			Ring(Origin, Range, 1.5f, MINT.WithAlpha(0.9f), true);
			const auto Color = Blocked ? GOLD : MINT;
			Line(Origin, End, 2.8f, INK.WithAlpha(0.52f));
			Line(Origin, End, 1.4f, Color);
			Dot(End, 4, INK);
			Dot(End, 2.6f, Color);
		}

		void Hammer(vec2 Center, float Radius, bool Contact)
		{
			const ColorRGBA Color = Contact ? MINT : GOLD;
			Dot(Center, Radius, Color.WithAlpha(Contact ? 0.28f : 0.13f));
			Ring(Center, Radius, 2.8f, INK.WithAlpha(0.68f));
			Ring(Center, Radius, 1.6f, Color);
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
			Draw.Line(Screen, End, 2.0f, SKY);
			Draw.Ring(End, 5, 1.5f, SKY);
			return;
		}
		if(Weapon != WEAPON_GUN && Weapon != WEAPON_GRENADE && Weapon != WEAPON_SHOTGUN)
			return;

		const bool Grenade = Weapon == WEAPON_GRENADE;
		const bool Shotgun = Weapon == WEAPON_SHOTGUN;
		const float Speed = Grenade ? Tune.m_GrenadeSpeed : Shotgun ? Tune.m_ShotgunSpeed :
									      Tune.m_GunSpeed;
		const float Curvature = Grenade ? Tune.m_GrenadeCurvature : Shotgun ? Tune.m_ShotgunCurvature :
										      Tune.m_GunCurvature;
		const float Lifetime = Grenade ? Tune.m_GrenadeLifetime : Shotgun ? Tune.m_ShotgunLifetime :
										    Tune.m_GunLifetime;
		const vec2 Start = World + Aim * Meow::HAMMER_OFFSET;
		vec2 Prev = Start;
		const int Steps = std::clamp((int)(Lifetime * SERVER_TICK_SPEED), 0, SERVER_TICK_SPEED * 5);
		for(int i = 1; i <= Steps; ++i)
		{
			const vec2 Next = CalcPos(Start, Aim, Curvature, Speed, (float)i / SERVER_TICK_SPEED);
			if(distance(Prev, Next) > 1024 || distance(Start, Next) > 8192)
				break;
			vec2 Hit;
			const bool Blocked = pCollision->IntersectLine(Prev, Next, &Hit, nullptr) != 0;
			const vec2 At = Screen + (Hit - World) * Scale;
			Draw.Dot(At, 2.5f, INK.WithAlpha(0.75f));
			Draw.Dot(At, 1.6f, SKY);
			if(Blocked || i == Steps)
			{
				Draw.Ring(At, 5, 1.7f, SKY);
				break;
			}
			Prev = Next;
		}
	}
}

void Meow::DrawEspPreview(IGraphics *pG, const CUIRect &Area, vec2 Aim)
{
	const vec2 Center = Area.Center();
	const float R = std::min(Area.h * 0.39f, Area.w * 0.25f);
	const vec2 A = Center + vec2(0.75f, -0.37f) * R;
	const vec2 B = Center + vec2(-1.32f, 0.54f) * R;
	COverlay Draw(pG);
	for(float X = Center.x - 12 * 20; X < Area.x + Area.w; X += 20)
		Draw.Line(vec2(X, Area.y), vec2(X, Area.y + Area.h), 0.75f, WHITE.WithAlpha(0.075f));
	for(float Y = Center.y - 6 * 20; Y < Area.y + Area.h; Y += 20)
		Draw.Line(vec2(Area.x, Y), vec2(Area.x + Area.w, Y), 0.75f, WHITE.WithAlpha(0.075f));
	if(g_Config.m_MeowEspCone)
		Draw.Cone(Center, Aim, R * 1.2f);
	if(g_Config.m_MeowEspHook)
		Draw.Hook(Center, R, Center + Aim * R, false);
	if(g_Config.m_MeowEspHammer)
		Draw.Hammer(Center + Aim * 10, 20, false);
	if(g_Config.m_MeowEspWeapon)
		for(int i = 1; i < 13; ++i)
			Draw.Dot(Center + Aim * (i * 11.0f) + vec2(0, i * i * 0.38f), 1.8f, SKY);
	if(g_Config.m_MeowEspTracers)
	{
		Draw.Line(Center, A, 1.6f, MINT.WithAlpha(0.63f));
		Draw.Line(Center, B, 1.6f, ROSE.WithAlpha(0.63f));
	}
	if(g_Config.m_MeowEspBoxes)
	{
		Draw.Frame(A, 15, MINT);
		Draw.Frame(B, 15, ROSE);
	}
	for(vec2 P : {A, B})
	{
		Draw.Dot(P, 11, INK);
		Draw.Dot(P, 9.5f, P == A ? MINT : ROSE);
		Draw.Dot(P + vec2(2, -2), 3, WHITE);
		Draw.Dot(P + vec2(6, -2), 3, WHITE);
		Draw.Dot(P + vec2(3, -2), 1.2f, INK);
		Draw.Dot(P + vec2(7, -2), 1.2f, INK);
	}
	if(g_Config.m_MeowEspArrows)
		Draw.Arrow(vec2(Area.x + Area.w - 19, Center.y - 12), vec2(1, 0), ROSE);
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
	const float Alpha = g_Config.m_MeowEspOpacity / 100.0f;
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
	std::partial_sort(aTees.begin(), aTees.begin() + Limit, aTees.begin() + Count, [](const CTee &A, const CTee &B) {
		return A.m_Distance == B.m_Distance ? A.m_Id < B.m_Id : A.m_Distance < B.m_Distance;
	});

	bool HookBlocked = false;
	float ClearDistance = HookRange;
	Ui()->MapScreen();
	{
		COverlay Draw(Graphics());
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
				if(g_Config.m_MeowEspTracers && Tee.m_Distance * Scale > Box * 2)
				{
					const vec2 A = Pos + D * Box;
					const vec2 B = Tee.m_Pos - D * Box;
					Draw.Line(A, B, 2.6f, INK.WithAlpha(0.55f));
					Draw.Line(A, B, 1.4f, Tee.m_Color.WithAlpha(0.85f));
				}
				if(g_Config.m_MeowEspBoxes)
					Draw.Frame(Tee.m_Pos, Box, Tee.m_Color);
			}
			else if(g_Config.m_MeowEspArrows)
			{
				const vec2 Offset = Tee.m_Pos - Screen.Center();
				const vec2 HalfView(Screen.w / 2 - 22, Screen.h / 2 - 28);
				Draw.Arrow(Screen.Center() + Meow::EdgePosition(Offset, HalfView), normalize(Offset), Tee.m_Color);
			}
		}
	}

	auto Tag = [&](vec2 At, const char *pText, ColorRGBA Color, float FontSize) {
		const float W = TextRender()->TextWidth(FontSize, pText) + 12;
		const float X = std::clamp(At.x - W * 0.5f, 2.0f, std::max(2.0f, Screen.w - W - 2));
		const float Y = std::clamp(At.y, 3.0f, Screen.h - FontSize - 9);
		Graphics()->DrawRect(X, Y, W, FontSize + 6, INK.WithAlpha(0.88f * Alpha), IGraphics::CORNER_ALL, 4);
		TextRender()->TextColor(Color.WithAlpha(Alpha));
		TextRender()->Text(X + 6, Y + 3, FontSize, pText);
	};
	char aText[160];
	if(Esp && g_Config.m_MeowEspTags)
	{
		for(int i = Limit - 1; i >= 0; --i)
		{
			const auto &Tee = aTees[i];
			if(!Tee.m_Onscreen)
				continue;
			const char *pName = GameClient()->m_aClients[Tee.m_Id].m_aName;
			str_format(aText, sizeof(aText), "%s%s%.1f tiles%s", g_Config.m_ClNamePlates ? "" : pName, g_Config.m_ClNamePlates ? "" : "  /  ", Tee.m_Distance / 32.0f, Tee.m_Frozen ? "  /  FROZEN" : "");
			Tag(Tee.m_Pos + vec2(0, Box + 5), aText, Tee.m_Color, 10.5f);
		}
	}
	if(Esp && g_Config.m_MeowEspHook && HookRange >= Meow::HOOK_START)
	{
		if(HookBlocked)
			str_format(aText, sizeof(aText), "HOOK   %.1f / %.1f tiles", ClearDistance / 32.0f, HookRange / 32.0f);
		else
			str_format(aText, sizeof(aText), "HOOK   %.1f tiles", HookRange / 32.0f);
		const float Y = Pos.y + HookRange * Scale;
		const vec2 Anchor = Y + 25 < Screen.h ? vec2(Pos.x, Y + 4) : vec2(Screen.Center().x, 60);
		Tag(Anchor, aText, HookBlocked ? GOLD : MINT, 10.5f);
	}
	if(Controls.GapHeld())
	{
		const char *pHint = !Controls.GapWidth() ? "No gap nearby" : Controls.GapAligned() ? "Centered" : "Aligning";
		const float Offset = Controls.GapWidth() && Controls.GapCenter().y >= World.y ? -Box - 27 : Box + 11;
		Tag(Pos + vec2(0, Offset), pHint, !Controls.GapWidth() ? GRAY : Controls.GapAligned() ? MINT : SKY, 11);
	}
	TextRender()->TextColor(TextRender()->DefaultTextColor());
	// Composite last so world labels and guide lines cannot bleed through the map.
	if(Minimap)
	{
		std::array<Meow::CMapMarker, MAX_CLIENTS> aMarkers;
		for(int i = 0; i < Limit; ++i)
			aMarkers[i] = {aTees[i].m_Delta, aTees[i].m_Color, aTees[i].m_Frozen};
		const vec2 Size = Meow::MinimapSize();
		const CUIRect Map{g_Config.m_MeowMapRight ? Screen.w - Size.x - 16 : 16, 104, Size.x, Size.y};
		Meow::DrawMinimap(Graphics(), Ui(), Map, Collision(), World, Aim, std::span(aMarkers).first(Limit));
	}
	Graphics()->MapScreenToSize(m_Width, m_Height);
}
