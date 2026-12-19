#include "menus.h"
#include "menus_settings_meow.h"
#include "meow.h"

#include <engine/graphics.h>
#include <engine/textrender.h>

#include <generated/client_data.h>

#include <game/client/animstate.h>
#include <game/client/gameclient.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>

void CMenus::RenderMeowStudio(CUIRect MainView)
{
	using Meow::Row;
	const Meow::CSettingsStyle Style(Ui(), Graphics(), TextRender());
	const ColorRGBA Accent = Meow::Accent();
	const ColorRGBA White = Meow::WHITE;
	const ColorRGBA Soft = Meow::SOFT;
	const ColorRGBA Ink = Meow::INK;
	const ColorRGBA Panel = Meow::PANEL;
	auto Choices = [&](CUIRect &Column, const char *pTitle, auto &aIds, const auto &apNames, int Value, bool Compact = true) {
		Style.Text(Row(Column, Compact ? 20 : 24, Compact ? 5 : 8), pTitle, 15);
		return Style.Options(Row(Column, Compact ? 34 : 37, Compact ? 9 : 19), aIds, apNames, Value);
	};

	CUIRect Left, Right;
	MainView.VSplitMid(&Left, &Right, 24);
	CUIRect Stage = Row(Left, MainView.h - 227, 16);
	Stage.Draw(Panel, IGraphics::CORNER_ALL, 9);
	Stage.Margin(3, &Stage);
	const float Now = Client()->LocalTime();
	static float s_JumpAt = -1;
	static CButtonContainer s_Stage;
	if(Ui()->DoButtonLogic(&s_Stage, 0, &Stage, BUTTONFLAG_LEFT))
		s_JumpAt = Now;
	if(Now - s_JumpAt > 1.65f && g_Config.m_MeowMotion)
		s_JumpAt = Now;
	const float Age = Now - s_JumpAt;
	const float Time = g_Config.m_MeowMotion ? Now : 0;
	const float Floor = Stage.y + Stage.h - 49;
	const float Speed = Stage.w * 0.88f;
	auto At = [&](float Lag) {
		const float Phase = std::clamp((Age - Lag) / 0.86f, 0.0f, 1.0f);
		return vec2(Stage.x + Stage.w * 0.63f - Lag * Speed, Floor - 20 - 285 * Phase * (1 - Phase));
	};

	Ui()->ClipEnable(&Stage);
	Graphics()->TextureSet(g_pData->m_aImages[IMAGE_MEOW].m_Id);
	Graphics()->QuadsBegin();
	Graphics()->SetColor(1, 1, 1, 1);
	Graphics()->QuadsSetSubset(0.11f, 0, 0.65f, 0.87f);
	IGraphics::CQuadItem Scene(Stage.x, Stage.y, Stage.w, Stage.h);
	Graphics()->QuadsDrawTL(&Scene, 1);
	Graphics()->QuadsEnd();
	Stage.Draw4(Ink.WithAlpha(0.16f), Ink.WithAlpha(0.04f), Ink.WithAlpha(0.34f), Ink.WithAlpha(0.37f), IGraphics::CORNER_NONE, 0);
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	if(g_Config.m_MeowTheme && g_Config.m_MeowMotion)
		Meow::Weather(Graphics(), vec2(Stage.x, Stage.y), vec2(Stage.w, Stage.h), Time, 0.68f);
	if(g_Config.m_MeowTrail)
	{
		vec2 Edge(0, 0);
		const float Duration = g_Config.m_MeowTrailDuration / 1000.0f;
		for(int i = 1; i * 0.01f < Duration; ++i)
		{
			const float Lag = i * 0.01f;
			Meow::Trail(Graphics(), At(Lag - 0.01f), At(Lag), Edge, 1 - Lag / Duration, Time, 21, i);
		}
	}
	Meow::Burst(Graphics(), At(Age), Age, 21);
	Meow::Buddy(Graphics(), At(0) + vec2(-49, -32), 14, Time, -1);
	Graphics()->QuadsEnd();

	const CUIRect Track{Stage.x, Floor, Stage.w, 49};
	Track.Draw(Ink, IGraphics::CORNER_NONE, 0);
	Graphics()->DrawRect(Track.x, Floor, Track.w, 2, Accent, IGraphics::CORNER_NONE, 0);
	for(float X = Track.x - std::fmod(Time * Speed, 24.0f); X < Track.x + Track.w; X += 24)
		Graphics()->DrawRect(X, Floor + 5, 14, 2, Accent.WithAlpha(0.47f), IGraphics::CORNER_NONE, 0);

	CTeeRenderInfo Info;
	Info.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
	Info.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
	Info.m_Size = 65;
	RenderTools()->RenderTee(CAnimState::GetIdle(), &Info, Age < 0.45f ? EMOTE_HAPPY : g_Config.m_ClPlayerDefaultEyes, vec2(1, 0), At(0) + vec2(0, 5));
	Style.Text({Stage.x + 12, Stage.y + 10, Stage.w - 24, 21}, "Live preview", 13, White);
	Style.Text({Track.x, Floor + 10, Track.w, 36}, "Click to jump", 13, Ui()->HotItem() == &s_Stage ? Accent : Soft, TEXTALIGN_MC);
	Ui()->ClipDisable();

	static CButtonContainer s_aWeather[5], s_aTrails[4], s_aBuddy[4], s_aBurst[4];
	const char *apWeather[] = {"Off", "Petals", "Snow", "Fireflies", "Meteors"};
	const int Weather = g_Config.m_MeowTheme && g_Config.m_MeowMotion ? g_Config.m_MeowWeather + 1 : 0;
	const int NewWeather = Choices(Left, "Home animation", s_aWeather, apWeather, Weather, false);
	if(NewWeather != Weather)
	{
		g_Config.m_MeowMotion = NewWeather != 0;
		if(NewWeather)
		{
			g_Config.m_MeowTheme = 1;
			g_Config.m_MeowWeather = NewWeather - 1;
		}
	}

	CUIRect Colors = Row(Left, 44);
	Style.Text(Colors, "Accent color", 16, White);
	static CButtonContainer s_aColors[std::size(Meow::COLORS)];
	for(int i = (int)std::size(Meow::COLORS) - 1; i >= 0; --i)
	{
		CUIRect Swatch, Fill;
		Colors.VSplitRight(34, &Colors, &Swatch);
		Swatch.HMargin(5, &Swatch);
		if(g_Config.m_MeowAccent == i || Ui()->HotItem() == &s_aColors[i])
			Swatch.Draw(White, IGraphics::CORNER_ALL, 17);
		Swatch.Margin(3, &Fill);
		Fill.Draw(Meow::COLORS[i], IGraphics::CORNER_ALL, 14);
		if(Ui()->DoButtonLogic(&s_aColors[i], 0, &Swatch, BUTTONFLAG_LEFT))
			g_Config.m_MeowAccent = i;
	}
	Style.Text(Row(Left, 25), "Only you can see your effects.", 12, Soft);

	const char *apBuddy[] = {"Off", "Kitten", "Ghost", "Bunny"};
	g_Config.m_MeowBuddy = Choices(Right, "Flying pet", s_aBuddy, apBuddy, g_Config.m_MeowBuddy);
	const char *apBurst[] = {"Off", "Stars", "Hearts", "Confetti"};
	const int Burst = Choices(Right, "Jump effects", s_aBurst, apBurst, g_Config.m_MeowBurst);
	if(Burst != g_Config.m_MeowBurst)
	{
		g_Config.m_MeowBurst = Burst;
		s_JumpAt = Now;
	}
	const char *apTrails[] = {"Off", "Ribbon", "Stars", "Bubbles"};
	const int Shape = g_Config.m_MeowTrail ? std::max(1, g_Config.m_MeowTrailStyle) : 0;
	const int Trail = Choices(Right, "Trail shape", s_aTrails, apTrails, Shape);
	if(Trail != Shape)
	{
		g_Config.m_MeowTrail = Trail != 0;
		if(Trail)
		{
			g_Config.m_MeowTrailPalette = Meow::TrailPalette();
			g_Config.m_MeowTrailStyle = Trail == 1 ? 0 : Trail;
		}
	}

	constexpr int Columns = 6;
	constexpr int NumPalettes = std::size(Meow::TRAIL_PALETTES);
	static CButtonContainer s_aPalettes[NumPalettes];
	const CUIRect PaletteTitle = Row(Right, 22, 5);
	Style.Text(PaletteTitle, "Trail colors", 16, White);
	const int Selected = Meow::TrailPalette();
	Style.Text(PaletteTitle, g_Config.m_MeowTrail ? Meow::TRAIL_PALETTES[Selected].m_pName : "Pick a color to start", 13, Soft, TEXTALIGN_MR);
	const float Cell = (Right.w + 5) / Columns;
	CUIRect Line;
	for(int i = 0; i < NumPalettes; ++i)
	{
		if(i % Columns == 0)
			Line = Row(Right, 30, 5);
		const auto &Palette = Meow::TRAIL_PALETTES[i];
		const CUIRect Area{Line.x + (i % Columns) * Cell, Line.y, Cell - 5, Line.h};
		const bool Hot = Ui()->HotItem() == &s_aPalettes[i];
		Area.Draw(i == Selected ? White : Hot ? Accent : Panel, IGraphics::CORNER_ALL, 5);
		CUIRect Border, Flag;
		Area.Margin(2, &Border);
		Border.Draw(Ink, IGraphics::CORNER_ALL, 3);
		Area.Margin(4, &Flag);
		const int Stripes = std::max(1, Palette.m_Count);
		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		for(int j = 0; j < Stripes; ++j)
		{
			CUIRect Band = Flag;
			// Vertical swatches distinguish the animated rainbow from Pride stripes.
			if(i == 1)
			{
				Band.w /= Stripes;
				Band.x += j * Band.w;
			}
			else
			{
				Band.h /= Stripes;
				Band.y += j * Band.h;
			}
			Graphics()->SetColor(Palette.Color(j));
			IGraphics::CQuadItem Stripe(Band.x, Band.y, Band.w, Band.h);
			Graphics()->QuadsDrawTL(&Stripe, 1);
		}
		Graphics()->QuadsEnd();
		Ui()->DoToolTip(&s_aPalettes[i], &Area, Palette.m_pName);
		if(Ui()->DoButtonLogic(&s_aPalettes[i], i == Selected, &Area, BUTTONFLAG_LEFT))
		{
			if(g_Config.m_MeowTrailStyle == 1)
				g_Config.m_MeowTrailStyle = 0;
			g_Config.m_MeowTrailPalette = i;
			g_Config.m_MeowTrail = 1;
		}
	}

	CUIRect Duration = Row(Right, 24, 14);
	if(g_Config.m_MeowTrail)
		Style.Slider(Duration, "Duration", g_Config.m_MeowTrailDuration, 80, 600, " ms");
	else
		Style.Text(Duration, "Choose a trail to change its duration.", 12, Soft);

	CUIRect Shuffle, Reset;
	Row(Right, 39, 8).VSplitMid(&Shuffle, &Reset, 8);
	static CButtonContainer s_Shuffle, s_Reset;
	if(Style.Button(s_Shuffle, Shuffle, "Surprise me", true))
	{
		g_Config.m_MeowAccent = (g_Config.m_MeowAccent + 1 + rand() % 3) % 4;
		g_Config.m_MeowBuddy = 1 + rand() % 3;
		g_Config.m_MeowBurst = 1 + rand() % 3;
		g_Config.m_MeowTrail = 1;
		const int aShapes[] = {0, 2, 3};
		g_Config.m_MeowTrailStyle = aShapes[rand() % std::size(aShapes)];
		g_Config.m_MeowTrailPalette = rand() % NumPalettes;
		g_Config.m_MeowWeather = rand() % 4;
		s_JumpAt = Now;
	}
	if(Style.Button(s_Reset, Reset, "Reset effects"))
	{
		g_Config.m_MeowAccent = 0;
		g_Config.m_MeowBuddy = 0;
		g_Config.m_MeowBurst = 0;
		g_Config.m_MeowTrail = 1;
		g_Config.m_MeowTrailStyle = 0;
		g_Config.m_MeowTrailPalette = 0;
		g_Config.m_MeowTrailDuration = 240;
		g_Config.m_MeowWeather = 0;
	}
	if(MainView.h >= 450)
		Style.Text(Row(Right, 25), "Your choices are saved automatically.", 12, Soft);

	// Presets only change cosmetics, preserving the user's motion preference.
	struct CLook
	{
		const char *m_pName;
		int m_Accent, m_Buddy, m_Burst, m_Trail, m_Weather;
	};
	static constexpr CLook s_aLooks[] = {
		{"Sakura", 0, 1, 2, 1, 0},
		{"Nebula", 1, 2, 1, 2, 3},
		{"Frost", 2, 3, 1, 3, 1},
		{"Sunset", 3, 1, 3, 0, 2}};
	static CButtonContainer s_aLookButtons[std::size(s_aLooks)];
	CUIRect Presets;
	MainView.HSplitBottom(34, nullptr, &Presets);
	CUIRect Caption;
	Presets.VSplitLeft(103, &Caption, &Presets);
	Style.Text(Caption, "Quick looks", 15, White);
	const float W = (Presets.w + 7) / std::size(s_aLooks);
	for(int i = 0; i < (int)std::size(s_aLooks); ++i)
	{
		const CLook &Look = s_aLooks[i];
		const CUIRect Area{Presets.x + W * i, Presets.y, W - 7, Presets.h};
		if(Style.Button(s_aLookButtons[i], Area, Look.m_pName))
		{
			g_Config.m_MeowAccent = Look.m_Accent;
			g_Config.m_MeowBuddy = Look.m_Buddy;
			g_Config.m_MeowBurst = Look.m_Burst;
			g_Config.m_MeowTrail = 1;
			g_Config.m_MeowTrailStyle = Look.m_Trail == 1 ? 0 : Look.m_Trail;
			g_Config.m_MeowTrailPalette = Look.m_Trail == 1 ? 1 : 0;
			g_Config.m_MeowWeather = Look.m_Weather;
			s_JumpAt = Now;
		}
		Graphics()->DrawRect(Area.x + 8, Area.y + 13, 8, 8, Meow::COLORS[Look.m_Accent], IGraphics::CORNER_ALL, 4);
	}
}
