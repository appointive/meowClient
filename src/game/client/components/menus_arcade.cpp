#include "menus_start.h"
#include "meow.h"

#include <base/str.h>
#include <base/time.h>

#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/textrender.h>

#include <generated/client_data.h>

#include <game/client/animstate.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>

#include <algorithm>
#include <cmath>

void CMenusStart::OpenArcade()
{
	m_ArcadeOpen = true;
	m_Arcade = CStarfall();
	m_Paused = false;
	m_LastFrame = Client()->LocalTime();
	m_LastMouseX = Ui()->MousePos().x;
}

void CMenusStart::RenderArcade()
{
	const CUIRect Screen = *Ui()->Screen();
	const float X = Screen.Center().x - CStarfall::WIDTH / 2;
	const CUIRect Board{X, 153, CStarfall::WIDTH, CStarfall::HEIGHT};
	const ColorRGBA Ink(0.034f, 0.045f, 0.12f);
	const ColorRGBA White(1, 1, 1);
	const ColorRGBA Muted(0.75f, 0.79f, 0.93f);
	const ColorRGBA Gold(1, 0.82f, 0.32f);
	const ColorRGBA Red(1, 0.28f, 0.41f);
	const ColorRGBA Mint(0.34f, 1, 0.88f);
	const ColorRGBA Accent = Meow::Accent();
	const float Now = Client()->LocalTime();
	const float Dt = std::clamp(Now - m_LastFrame, 0.0f, 0.05f);
	m_LastFrame = Now;
	auto Label = [&](CUIRect Area, const char *pText, float Size, ColorRGBA Color, int Align = TEXTALIGN_ML) {
		SLabelProperties Props;
		Props.SetColor(Color);
		Ui()->DoLabel(&Area, pText, Size, Align, Props);
	};
	auto Button = [&](CButtonContainer &Id, CUIRect Area, const char *pText, bool Primary) {
		const bool Hot = Ui()->HotItem() == &Id;
		Area.Draw(Primary ? (Hot ? White : Accent) : (Hot ? Accent.WithAlpha(0.5f) : White.WithAlpha(0.11f)), IGraphics::CORNER_ALL, 8);
		const ColorRGBA Outline = TextRender()->GetTextOutlineColor();
		TextRender()->TextOutlineColor(0, 0, 0, 0);
		Label(Area, pText, Primary ? 16 : 13, Primary ? Ink : White, TEXTALIGN_MC);
		TextRender()->TextOutlineColor(Outline);
		return Ui()->DoButtonLogic(&Id, 0, &Area, BUTTONFLAG_LEFT);
	};

	Screen.Draw(Ink.WithAlpha(0.58f), IGraphics::CORNER_NONE, 0);
	CUIRect Frame{X - 18, 30, Board.w + 36, 540};
	Frame.Draw(Accent.WithAlpha(0.75f), IGraphics::CORNER_ALL, 19);
	Frame.Margin(1, &Frame);
	Frame.Draw(Ink, IGraphics::CORNER_ALL, 18);
	static CButtonContainer s_Exit, s_Pause, s_Start;
	if(Button(s_Exit, {X + 536, 54, 104, 32}, "Exit   ·   Esc", false) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE))
	{
		CloseArcade();
		return;
	}

	CStarfall &Game = m_Arcade;
	if(Game.m_Started && !Game.Finished())
	{
		if(Button(s_Pause, {X + 424, 54, 104, 32}, m_Paused ? "Resume   ·   P" : "Pause   ·   P", false) || CheckHotKey(KEY_P))
		{
			m_Paused = !m_Paused;
			m_LastMouseX = Ui()->MousePos().x;
		}
		if(GameClient()->m_GameConsole.IsActive() || !Kernel()->RequestInterface<IEngineGraphics>()->WindowActive())
			m_Paused = true;
		if(!m_Paused)
		{
			const float MouseX = Ui()->MousePos().x;
			if(MouseX != m_LastMouseX)
				m_TargetX = MouseX - X;
			m_LastMouseX = MouseX;
			const int Arrow = (int)Input()->KeyIsPressed(KEY_RIGHT) - (int)Input()->KeyIsPressed(KEY_LEFT);
			if(Arrow)
				m_TargetX = Game.m_X + Arrow * 490 * Dt;

			const int Lives = Game.m_Lives;
			const float Shield = Game.m_Shield;
			const int Score = Game.m_Score;
			Game.Tick(Dt, m_TargetX);
			if(Game.m_Lives < Lives)
				GameClient()->m_Sounds.Play(CSounds::CHN_GUI, SOUND_PLAYER_PAIN_SHORT, 0.65f);
			else if(Game.m_Shield > Shield)
				GameClient()->m_Sounds.Play(CSounds::CHN_GUI, SOUND_PICKUP_ARMOR, 0.65f);
			else if(Game.m_Score > Score)
				GameClient()->m_Sounds.Play(CSounds::CHN_GUI, SOUND_PICKUP_HEALTH, 0.32f);
			g_Config.m_MeowStarfallBest = std::max(g_Config.m_MeowStarfallBest, Game.m_Score);
		}
	}

	Label({X, 43, 320, 16}, "M E O W    /    A R C A D E", 10, Accent);
	Label({X - 1, 58, 300, 34}, "Starfall", 29, White);
	const int Best = g_Config.m_MeowStarfallBest;
	const int Tier = Best >= 800 ? 3 : Best >= 400 ? 2 : Best >= 150 ? 1 : 0;
	const char *apBadges[] = {"Bronze at 150 points", "Bronze   /   Silver at 400", "Silver   /   Gold at 800", "Gold   /   Star catcher"};
	const ColorRGBA aMetals[] = {Muted, ColorRGBA(1, 0.63f, 0.40f), ColorRGBA(0.82f, 0.90f, 1), Gold};
	const CUIRect Badge{X + 147, 56, 205, 28};
	Badge.Draw(aMetals[Tier].WithAlpha(0.11f), IGraphics::CORNER_ALL, 14);
	Label({Badge.x + 28, Badge.y, Badge.w - 35, Badge.h}, apBadges[Tier], 12, aMetals[Tier], TEXTALIGN_MC);
	char aText[96];
	str_format(aText, sizeof(aText), "%05d", Game.m_Score);
	Label({X, 101, 72, 32}, aText, 21, Gold);
	str_format(aText, sizeof(aText), "x%d", Game.Multiplier());
	const CUIRect Combo{X + 82, 105, 37, 24};
	Combo.Draw(Accent.WithAlpha(0.21f), IGraphics::CORNER_ALL, 6);
	Label(Combo, aText, 14, Accent, TEXTALIGN_MC);
	str_format(aText, sizeof(aText), "Best  %05d", g_Config.m_MeowStarfallBest);
	Label({X + 138, 101, 158, 32}, aText, 14, Muted);
	str_format(aText, sizeof(aText), "0:%02d", (int)std::ceil(CStarfall::DURATION - Game.m_Time));
	Label({X + 273, 101, 94, 32}, aText, 19, Game.m_Time > 35 ? Red : White, TEXTALIGN_MC);
	if(Game.m_Shield > 0)
	{
		str_format(aText, sizeof(aText), "Shield  %.1fs", Game.m_Shield);
		Label({X + 392, 101, 145, 32}, aText, 14, Mint, TEXTALIGN_MR);
	}
	const CUIRect Timer{X, 139, Board.w, 4};
	Timer.Draw(White.WithAlpha(0.12f), IGraphics::CORNER_ALL, 2);
	CUIRect Remaining;
	Timer.VSplitLeft(Board.w * (1 - Game.m_Time / CStarfall::DURATION), &Remaining, nullptr);
	if(Remaining.w > 0)
		Remaining.Draw(Accent, IGraphics::CORNER_NONE, 0);
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Meow::Star(Graphics(), vec2(Badge.x + 17, Badge.y + 14), 8, -pi / 2, aMetals[Tier]);
	for(int i = 0; i < 3; ++i)
		Meow::Heart(Graphics(), vec2(X + 574 + i * 27, 117), 10, i < Game.m_Lives ? Red : Muted.WithAlpha(0.24f));
	Graphics()->QuadsEnd();

	const vec2 Origin(X, Board.y);
	Ui()->ClipEnable(&Board);
	Graphics()->TextureSet(g_pData->m_aImages[IMAGE_MEOW].m_Id);
	Graphics()->QuadsBegin();
	Graphics()->SetColor(1, 1, 1, 1);
	Graphics()->QuadsSetSubset(0.24f, 0, 0.69f, 0.4f);
	IGraphics::CQuadItem Sky(Board.x, Board.y, Board.w, Board.h);
	Graphics()->QuadsDrawTL(&Sky, 1);
	Graphics()->QuadsEnd();
	Board.Draw4(Ink.WithAlpha(0.16f), Ink.WithAlpha(0.16f), Accent.WithAlpha(0.31f), Ink.WithAlpha(0.4f), IGraphics::CORNER_NONE, 0);
	auto DropIcon = [&](vec2 Pos, CStarfall::EKind Kind, float R, float Angle) {
		const ColorRGBA Color = Kind == CStarfall::EKind::STAR ? Gold : Kind == CStarfall::EKind::SHIELD ? Mint :
														   Red;
		Graphics()->SetColor(Color.WithAlpha(0.15f));
		Graphics()->DrawCircle(Pos.x, Pos.y, R * 1.48f, 24);
		if(Kind == CStarfall::EKind::SHIELD)
		{
			Graphics()->SetColor(Color);
			Graphics()->DrawCircle(Pos.x, Pos.y, R, 24);
			Graphics()->SetColor(Ink);
			Graphics()->DrawCircle(Pos.x, Pos.y, R * 0.71f, 24);
			Meow::Star(Graphics(), Pos, R * 0.59f, 0, Color, 4);
		}
		else if(Kind == CStarfall::EKind::STAR)
		{
			Meow::Star(Graphics(), Pos, R * 1.12f, Angle, Gold);
			Meow::Star(Graphics(), Pos, R * 0.54f, Angle, ColorRGBA(1, 0.97f, 0.69f));
		}
		else
		{
			Meow::Star(Graphics(), Pos, R * 1.19f, Angle, Red, 9);
			Graphics()->SetColor(Ink);
			Graphics()->DrawCircle(Pos.x, Pos.y, R * 0.64f, 16);
			Graphics()->SetColor(Red);
			for(int i : {-1, 1})
				Graphics()->DrawCircle(Pos.x + R * i * 0.26f, Pos.y, R * 0.13f, 12);
		}
	};

	const float Time = Game.m_Started ? Game.m_Time : (g_Config.m_MeowMotion ? Now : 0);
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	for(int i = 0; i < 42; ++i)
	{
		const float Twinkle = std::sin(i * 3.2f + Time * 1.8f);
		Meow::Star(Graphics(), Origin + vec2((i * 197 + 39) % 640, (i * 57 + 20) % 300), 1.9f + Twinkle, 0, White.WithAlpha(0.38f + 0.14f * Twinkle), 4);
	}
	for(const auto &Drop : Game.m_aDrops)
	{
		if(Drop.m_Speed > 0)
			DropIcon(Origin + vec2(Drop.m_X, Drop.m_Y), Drop.m_Kind, 13, Time * 2 + Drop.m_X);
	}
	for(const auto &Spark : Game.m_aSparks)
	{
		if(Spark.m_Life <= 0)
			continue;
		const float Fade = Spark.m_Life / 0.32f;
		const ColorRGBA Color = Spark.m_Kind == CStarfall::EKind::STAR ? Gold : Spark.m_Kind == CStarfall::EKind::SHIELD ? Mint :
																   Red;
		for(int i = 0; i < 10; ++i)
			Meow::Star(Graphics(), Origin + vec2(Spark.m_X, Spark.m_Y) + direction(i * pi / 5) * (52 - Fade * 38), 5 * Fade, i + Fade, Color.WithAlpha(Fade), 4);
	}
	const vec2 Player = Origin + vec2(Game.m_X, CStarfall::PLAYER_Y);
	if(Game.m_Shield > 0)
	{
		Graphics()->SetColor(Mint.WithAlpha(0.28f));
		Graphics()->DrawCircle(Player.x, Player.y, 30, 32);
		for(int i = 0; i < 8; ++i)
			Meow::Star(Graphics(), Player + direction(Time * 2 + i * pi / 4) * 29, 3.4f, Time, Mint, 4);
	}
	if(!Game.m_Started)
	{
		for(int i = 0; i < 6; ++i)
		{
			const float Offset = i % 2 ? 1 : -1;
			const vec2 P = Origin + vec2(320 + Offset * (205 + (i % 3) * 26), 60 + (i / 2) * 86 + 8 * std::sin(Time * 2 + i));
			DropIcon(P, CStarfall::EKind::STAR, i % 2 ? 12 : 17, Time * 0.6f + i);
		}
	}
	Graphics()->QuadsEnd();

	CTeeRenderInfo Info;
	Info.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
	Info.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
	Info.m_Size = 57;
	RenderTools()->RenderTee(CAnimState::GetIdle(), &Info, Game.m_Hit > 0 ? EMOTE_PAIN : Game.m_Combo >= 4 ? EMOTE_HAPPY :
														 EMOTE_NORMAL,
		vec2(0, -1), Player + vec2(0, 5));
	if(Game.m_Hit > 0)
		Board.Draw(Red.WithAlpha(Game.m_Hit * 0.4f), IGraphics::CORNER_NONE, 0);
	Ui()->ClipDisable();

	if(!Game.m_Started || Game.Finished() || m_Paused)
	{
		const bool Record = Game.Finished() && Game.m_Score > m_PreviousBest;
		const CUIRect Card{X + 136, Board.y + 48, 368, 183};
		Card.Draw(Ink.WithAlpha(0.91f), IGraphics::CORNER_ALL, 15);
		const char *pTitle = m_Paused ? "Paused" : !Game.m_Started ? "Catch the stars" :
						   Record                  ? "New personal best!" :
						   Game.m_Lives            ? "Time's up!" :
									     "Out of hearts";
		Label({Card.x, Card.y + 18, Card.w, 39}, pTitle, 26, Record ? Gold : White, TEXTALIGN_MC);
		if(Game.Finished())
			str_format(aText, sizeof(aText), "%d points   ·   Best %d", Game.m_Score, g_Config.m_MeowStarfallBest);
		else
			str_copy(aText, m_Paused ? "Your stars are waiting." : "40 seconds. Three hearts. Dodge the mines.");
		Label({Card.x, Card.y + 61, Card.w, 21}, aText, 13, Muted, TEXTALIGN_MC);
		const char *pAction = m_Paused ? "Resume" : Game.Finished() ? "Play again" :
									      "Start round";
		if(Button(s_Start, {X + 232, Board.y + 147, 176, 42}, pAction, true) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER) || CheckHotKey(KEY_SPACE))
		{
			if(!m_Paused)
			{
				Game.Start((unsigned)time_get());
				m_PreviousBest = g_Config.m_MeowStarfallBest;
				m_TargetX = Game.m_X;
			}
			m_LastMouseX = Ui()->MousePos().x;
			m_Paused = false;
		}
		Label({Card.x, Card.y + 149, Card.w, 18}, "or press Space", 11, Muted, TEXTALIGN_MC);
	}

	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	DropIcon(vec2(X + 14, 502), CStarfall::EKind::STAR, 10, -pi / 2);
	DropIcon(vec2(X + 260, 502), CStarfall::EKind::MINE, 10, 0);
	DropIcon(vec2(X + 441, 502), CStarfall::EKind::SHIELD, 10, 0);
	Graphics()->QuadsEnd();
	Label({X + 34, 488, 195, 28}, "Chain stars for up to x5", 13, White);
	Label({X + 280, 488, 134, 28}, "Lose a heart", 13, White);
	Label({X + 461, 488, 178, 28}, "Shield for 5 seconds", 13, White);
	Label({X, 527, Board.w, 24}, "Move with your mouse or the left and right arrow keys", 13, Muted, TEXTALIGN_MC);
}
