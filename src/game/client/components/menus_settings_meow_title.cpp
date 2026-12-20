#include "menus.h"
#include "menus_settings_meow.h"
#include "meow.h"

#include <generated/client_data.h>

#include <game/client/animstate.h>
#include <game/client/gameclient.h>

#include <algorithm>

void CMenus::RenderMeowTitle(CUIRect MainView)
{
	using Meow::Row;
	const Meow::CSettingsStyle Style(Ui(), Graphics(), TextRender());
	const ColorRGBA Accent = Meow::Accent();
	CUIRect Left, Right;
	MainView.VSplitMid(&Left, &Right, 24);

	static CLineInput s_Title(g_Config.m_MeowTitle, sizeof(g_Config.m_MeowTitle), Meow::MAX_TITLE_CHARS);
	s_Title.SetEmptyText("Type a title or pick a suggestion");
	const CUIRect Heading = Row(Left, 24, 6);
	Style.Text(Heading, "Your title", 17);
	const CUIRect InputBox = Row(Left, 36, 10);
	Ui()->DoClearableEditBox(&s_Title, &InputBox, 15);
	char aLength[32];
	str_format(aLength, sizeof(aLength), "%d / %d", (int)s_Title.GetNumChars(), Meow::MAX_TITLE_CHARS);
	Style.Text(Heading, aLength, 12, Meow::SOFT, TEXTALIGN_MR);
	CUIRect Show, Badge;
	Row(Left, 36, 12).VSplitMid(&Show, &Badge, 6);
	Style.Toggle(Show, "Show title", g_Config.m_MeowTitleShow);
	Style.Toggle(Badge, "Badge", g_Config.m_MeowTitleBadge);
	Ui()->DoToolTip(&g_Config.m_MeowTitleBadge, &Badge, "Add a dark background and a strip of your chosen colors.");

	CUIRect Stage = Row(Left, Left.h - 111, 12);
	Style.Text(Row(Left, 21, 5), "Try a title", 15);
	const CUIRect Ideas = Row(Left, 34, 9);
	const char *apIdeas[] = {"Moonlight", "Meow!", "Star Chaser"};
	static CButtonContainer s_aIdeas[std::size(apIdeas)];
	const float IdeaWidth = (Ideas.w - 12) / 3;
	for(int i = 0; i < (int)std::size(apIdeas); ++i)
	{
		const CUIRect Button{Ideas.x + i * (IdeaWidth + 6), Ideas.y, IdeaWidth, Ideas.h};
		if(Style.Button(s_aIdeas[i], Button, apIdeas[i]))
		{
			s_Title.Set(apIdeas[i]);
			g_Config.m_MeowTitleShow = 1;
		}
	}
	Style.Text(Row(Left, 20, 0), "Only you can see your title. Changes save automatically.", 12, Meow::SOFT);

	Style.Text(Row(Right, 24, 6), "Title colors", 17);
	const ColorRGBA aCustom[] = {color_cast<ColorRGBA>(ColorHSLA(g_Config.m_MeowTitleStart)), color_cast<ColorRGBA>(ColorHSLA(g_Config.m_MeowTitleEnd))};
	static CButtonContainer s_aColors[std::size(Meow::TRAIL_PALETTES)];
	const float Width = (Right.w - 12) / 3;
	CUIRect Line;
	for(int i = 0; i < (int)std::size(Meow::TRAIL_PALETTES); ++i)
	{
		if(i % 3 == 0)
			Line = Row(Right, 43, 6);
		const auto &Palette = Meow::TRAIL_PALETTES[i];
		const CUIRect Choice{Line.x + (i % 3) * (Width + 6), Line.y, Width, Line.h};
		const bool Hot = Ui()->HotItem() == &s_aColors[i];
		const bool Active = i == g_Config.m_MeowTitlePalette;
		Choice.Draw(Active ? Accent : (Hot ? Meow::SOFT : Meow::PANEL), IGraphics::CORNER_ALL, 6);
		CUIRect Inner;
		Choice.Margin(2, &Inner);
		Inner.Draw(Active ? ColorRGBA(0x302440) : Meow::PANEL, IGraphics::CORNER_ALL, 4);
		Inner.VMargin(7, &Inner);
		CUIRect Bar;
		Inner.HSplitBottom(14, &Inner, &Bar);
		Style.Text(Inner, i == 0 ? "Custom" : Palette.m_pName, 13, Meow::WHITE, TEXTALIGN_MC);
		const int Bands = i == 0 ? 2 : Palette.m_Count;
		const float BandWidth = Bar.w / Bands;
		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		for(int j = 0; j < Bands; ++j)
		{
			Graphics()->SetColor(i == 0 ? aCustom[j] : Palette.Color(j));
			IGraphics::CQuadItem Band(Bar.x + j * BandWidth, Bar.y, BandWidth, 8);
			Graphics()->QuadsDrawTL(&Band, 1);
		}
		Graphics()->QuadsEnd();
		if(Ui()->DoButtonLogic(&s_aColors[i], Active, &Choice, BUTTONFLAG_LEFT))
			g_Config.m_MeowTitlePalette = i;
	}

	CUIRect Custom = Row(Right, 32, 13);
	CUIRect Start, End;
	Custom.VSplitRight(50, &Custom, &End);
	Custom.VSplitRight(6, &Custom, nullptr);
	Custom.VSplitRight(50, &Custom, &Start);
	Style.Text(Custom, "Pick two colors", 14);
	DoButton_ColorPicker(&Start, &g_Config.m_MeowTitleStart, false);
	DoButton_ColorPicker(&End, &g_Config.m_MeowTitleEnd, false);
	if(Ui()->IsPopupOpen(&m_ColorPickerPopupContext) &&
		(m_ColorPickerPopupContext.m_pHslaColor == &g_Config.m_MeowTitleStart || m_ColorPickerPopupContext.m_pHslaColor == &g_Config.m_MeowTitleEnd))
		g_Config.m_MeowTitlePalette = 0;

	Style.Text(Row(Right, 22, 5), "Animation", 16);
	static CButtonContainer s_aModes[3];
	const char *apModes[] = {"Still", "Flow", "Cycle"};
	g_Config.m_MeowTitleMotion = Style.Options(Row(Right, 34, 5), s_aModes, apModes, g_Config.m_MeowTitleMotion);
	const char *apHints[] = {"Colors stay in place.", "Colors move across the letters.", "The whole title changes color together."};
	Style.Text(Row(Right, 20, 9), apHints[g_Config.m_MeowTitleMotion], 12, Meow::SOFT);
	Style.Slider(Row(Right, 28, 4), "Text size", g_Config.m_MeowTitleSize, 12, 26);
	if(g_Config.m_MeowTitleMotion)
		Style.Slider(Row(Right, 28, 0), "Speed", g_Config.m_MeowTitleSpeed, 25, 250, "%");

	// Preview the same lettering and badge used on the live nameplate.
	Stage.Draw(Meow::PANEL, IGraphics::CORNER_ALL, 9);
	Stage.Margin(3, &Stage);
	Ui()->ClipEnable(&Stage);
	Graphics()->TextureSet(g_pData->m_aImages[IMAGE_MEOW].m_Id);
	Graphics()->QuadsBegin();
	Graphics()->SetColor(1, 1, 1, 1);
	Graphics()->QuadsSetSubset(0.06f, 0.1f, 0.57f, 0.96f);
	IGraphics::CQuadItem Scene(Stage.x, Stage.y, Stage.w, Stage.h);
	Graphics()->QuadsDrawTL(&Scene, 1);
	Graphics()->QuadsEnd();
	Stage.Draw(Meow::INK.WithAlpha(0.36f), IGraphics::CORNER_NONE, 0);
	const bool Empty = !*str_utf8_skip_whitespaces(g_Config.m_MeowTitle);
	const CUIRect Caption{Stage.x + 12, Stage.y + 9, Stage.w - 24, 20};
	Style.Text(Caption, Empty ? "Sample title" : "Live preview", 13);
	Style.Text(Caption, !g_Config.m_MeowTitleShow || Empty ? "Hidden in game" : "Visible in game", 12, Meow::SOFT, TEXTALIGN_MR);
	const vec2 Tee = Stage.Center() + vec2(0, 40);
	CTeeRenderInfo Info;
	Info.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
	Info.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
	Info.m_Size = 78;
	const vec2 Look = Ui()->MousePos() - Tee;
	RenderTools()->RenderTee(CAnimState::GetIdle(), &Info, EMOTE_HAPPY, length(Look) > 1 ? normalize(Look) : vec2(1, 0), Tee);
	if(g_Config.m_ClNamePlatesOwn)
		Style.Text({Stage.x, Tee.y - 56, Stage.w, 20}, Client()->PlayerName(), 16, Meow::WHITE, TEXTALIGN_MC);
	Meow::DrawTitle(Graphics(), TextRender(), Empty ? apIdeas[0] : g_Config.m_MeowTitle, Tee - vec2(0, g_Config.m_ClNamePlatesOwn ? 60 : 46), std::min(Stage.w - 30, 288.0f), Client()->LocalTime());
	Ui()->ClipDisable();
}
