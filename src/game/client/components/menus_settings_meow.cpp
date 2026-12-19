#include "menus.h"
#include "menus_settings_meow.h"
#include "meow.h"
#include "meow_esp.h"
#include "meow_minimap.h"

#include <base/str.h>

#include <engine/discord.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>

#include <generated/client_data.h>

#include <game/client/animstate.h>
#include <game/client/gameclient.h>
#include <game/localization.h>

#include <algorithm>
#include <cmath>

void CMenus::OnConsoleInit()
{
	ConfigManager()->RegisterCallback(SaveMeowProfiles, this);
	Console()->Register("meow_profile", "i[slot] s[name] s[clan] s[skin] i[country] i[eyes] i[custom] i[body] i[feet]", CFGFLAG_CLIENT, ConMeowProfile, this, "Restore a saved MeowClient profile");
	Console()->Register("meow_load", "i[slot]", CFGFLAG_CLIENT, [](IConsole::IResult *pResult, void *pUserData) {
		const int Slot = pResult->GetInteger(0);
		if(in_range(Slot, 1, NUM_MEOW_PROFILES))
			static_cast<CMenus *>(pUserData)->LoadMeowProfile(Slot - 1); }, this, "Apply a saved player profile (1-4)");
	Console()->Register("meow_arcade", "", CFGFLAG_CLIENT, [](IConsole::IResult *, void *pUserData) {
		auto *pMenus = static_cast<CMenus *>(pUserData);
		if(pMenus->m_Popup != POPUP_NONE || pMenus->Client()->State() != IClient::STATE_OFFLINE)
			return;
		pMenus->SetShowStart(true);
		pMenus->m_MenusStart.OpenArcade(); }, this, "Open Starfall on the home screen");
	Console()->Register("meow_settings", "?i[page]", CFGFLAG_CLIENT, [](IConsole::IResult *pResult, void *pUserData) {
		auto *pMenus = static_cast<CMenus *>(pUserData);
		if(pMenus->m_Popup != POPUP_NONE)
			return;
		if(pMenus->Client()->State() == IClient::STATE_OFFLINE)
		{
			pMenus->SetShowStart(false);
			pMenus->SetMenuPage(PAGE_SETTINGS);
		}
		else if(pMenus->Client()->State() == IClient::STATE_ONLINE)
			pMenus->m_GamePage = PAGE_SETTINGS;
		else
			return;
		pMenus->m_MenusStart.CloseArcade();
		pMenus->m_MeowPage = static_cast<EMeowPage>(pResult->NumArguments() ? std::clamp(pResult->GetInteger(0), 0, (int)EMeowPage::MINIMAP) : 0);
		pMenus->SetActive(true);
		g_Config.m_UiSettingsPage = SETTINGS_MEOW; }, this, "Open profiles (0), Trails & FX (1), Assists (2), ESP (3) or Minimap (4)");
}

void CMenus::ConMeowProfile(IConsole::IResult *pResult, void *pUserData)
{
	const int Slot = pResult->GetInteger(0);
	if(!in_range(Slot, 1, NUM_MEOW_PROFILES))
		return;

	CMeowProfile &Profile = static_cast<CMenus *>(pUserData)->m_aMeowProfiles[Slot - 1];
	Profile.m_Saved = true;
	str_copy(Profile.m_aName, pResult->GetString(1));
	str_copy(Profile.m_aClan, pResult->GetString(2));
	str_copy(Profile.m_aSkin, pResult->GetString(3));
	Profile.m_Country = std::clamp(pResult->GetInteger(4), CountryCode::MINIMUM, CountryCode::MAXIMUM);
	Profile.m_Eyes = std::clamp(pResult->GetInteger(5), 0, (int)NUM_EMOTES - 1);
	Profile.m_CustomColor = pResult->GetInteger(6) != 0;
	Profile.m_Body = pResult->GetInteger(7) & 0xffffff;
	Profile.m_Feet = pResult->GetInteger(8) & 0xffffff;
}

void CMenus::SaveMeowProfiles(IConfigManager *pConfigManager, void *pUserData)
{
	const auto *pMenus = static_cast<CMenus *>(pUserData);
	for(int i = 0; i < NUM_MEOW_PROFILES; ++i)
	{
		const CMeowProfile &Profile = pMenus->m_aMeowProfiles[i];
		if(!Profile.m_Saved)
			continue;

		char aLine[256];
		str_format(aLine, sizeof(aLine), "meow_profile %d", i + 1);
		for(const char *pField : {Profile.m_aName, Profile.m_aClan, Profile.m_aSkin})
		{
			str_append(aLine, " \"");
			char *pDst = aLine + str_length(aLine);
			str_escape(&pDst, pField, aLine + sizeof(aLine) - 1);
			str_append(aLine, "\"");
		}
		char aColors[80];
		str_format(aColors, sizeof(aColors), " %d %d %d %u %u", Profile.m_Country, Profile.m_Eyes, Profile.m_CustomColor, Profile.m_Body, Profile.m_Feet);
		str_append(aLine, aColors);
		pConfigManager->WriteLine(aLine);
	}
}

void CMenus::SaveMeowProfile()
{
	CMeowProfile &Profile = m_aMeowProfiles[m_PendingProfile];
	Profile.m_Saved = true;
	str_copy(Profile.m_aName, g_Config.m_PlayerName);
	str_copy(Profile.m_aClan, g_Config.m_PlayerClan);
	str_copy(Profile.m_aSkin, g_Config.m_ClPlayerSkin);
	Profile.m_Country = g_Config.m_PlayerCountry;
	Profile.m_Eyes = g_Config.m_ClPlayerDefaultEyes;
	Profile.m_CustomColor = g_Config.m_ClPlayerUseCustomColor;
	Profile.m_Body = g_Config.m_ClPlayerColorBody;
	Profile.m_Feet = g_Config.m_ClPlayerColorFeet;
}

void CMenus::DeleteMeowProfile()
{
	m_aMeowProfiles[m_PendingProfile] = {};
}

void CMenus::LoadMeowProfile(int Slot)
{
	const CMeowProfile &Profile = m_aMeowProfiles[Slot];
	if(!Profile.m_Saved)
		return;
	str_copy(g_Config.m_PlayerName, Profile.m_aName);
	str_copy(g_Config.m_PlayerClan, Profile.m_aClan);
	str_copy(g_Config.m_ClPlayerSkin, Profile.m_aSkin);
	g_Config.m_PlayerCountry = Profile.m_Country;
	g_Config.m_ClPlayerDefaultEyes = Profile.m_Eyes;
	g_Config.m_ClPlayerUseCustomColor = Profile.m_CustomColor;
	g_Config.m_ClPlayerColorBody = Profile.m_Body;
	g_Config.m_ClPlayerColorFeet = Profile.m_Feet;
	if(Client()->State() != IClient::STATE_ONLINE)
		return;
	if(IsActive())
		m_NeedSendinfo = true;
	else
		GameClient()->SendInfo(false);
}

void CMenus::RenderMeowWelcome(CUIRect Screen)
{
	const float Width = std::min(364.0f, Screen.w - 48.0f);
	const float Left = Screen.x + std::min(Screen.w * 0.055f, (Screen.w - Width) / 2);
	const ColorRGBA Accent = Meow::Accent();
	const ColorRGBA Muted(0.78f, 0.82f, 0.94f, 1);
	const ColorRGBA Panel(0.04f, 0.055f, 0.14f, 0.91f);
	const CUIRect Card{Left, 167, Width, 335};
	Card.Draw(Panel, IGraphics::CORNER_ALL, 14);
	Graphics()->TextureSet(g_pData->m_aImages[IMAGE_MEOW_LOGO].m_Id);
	Graphics()->WrapClamp();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(1, 1, 1, 1);
	IGraphics::CQuadItem Logo(Left + Width / 2 - 141, 48, 282, 94);
	Graphics()->QuadsDrawTL(&Logo, 1);
	Graphics()->QuadsEnd();
	Graphics()->WrapNormal();

	auto Row = [&](float Y, float Height) {
		return CUIRect{Left + 22, Y, Width - 44, Height};
	};
	auto Text = [&](float Y, const char *pText, float Size, ColorRGBA Color, int Align = TEXTALIGN_ML) {
		const CUIRect Area = Row(Y, Size + 5);
		SLabelProperties Props;
		Props.SetColor(Color);
		Ui()->DoLabel(&Area, pText, Size, Align, Props);
	};
	auto Button = [&](CButtonContainer &Id, float Y, const char *pLabel, bool Primary) {
		const CUIRect Area = Row(Y, 36);
		const bool Hot = Ui()->HotItem() == &Id;
		Area.Draw(Primary ? Accent.WithAlpha(Hot ? 1 : 0.82f) : Muted.WithAlpha(Hot ? 0.30f : 0.12f), IGraphics::CORNER_ALL, 7);
		Ui()->DoLabel(&Area, pLabel, 15, TEXTALIGN_MC);
		return Ui()->DoButtonLogic(&Id, 0, &Area, BUTTONFLAG_LEFT);
	};

	static CButtonContainer s_Language, s_Ok, s_Continue, s_Tutorial;
	if(m_Popup == POPUP_LANGUAGE)
	{
		const CUIRect List = Row(189, 241);
		const bool Chosen = RenderLanguageSelection(List);
		if(Button(s_Ok, 444, Localize("Ok"), true) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) || Chosen)
			m_Popup = POPUP_FIRST_LAUNCH;
		return;
	}

	Text(188, Localize("Welcome to MeowClient"), 21, Accent);
	Text(225, Localize("Nickname"), 13, Muted);
	static CLineInput s_Name(g_Config.m_PlayerName, sizeof(g_Config.m_PlayerName));
	s_Name.SetEmptyText(Client()->PlayerName());
	const CUIRect Name = Row(249, 33);
	Ui()->DoEditBox(&s_Name, &Name, 15);

	const CUIRect OptIn = Row(298, 20);
	if(DoButton_CheckBox(&g_Config.m_BrIndicateFinished, Localize("Show my completed maps"), g_Config.m_BrIndicateFinished, &OptIn))
		g_Config.m_BrIndicateFinished ^= 1;
	Text(322, Localize("transmits your player name to info.ddnet.org"), 12, Muted);
	Text(365, Localize("New to DDNet? Learn to jump and hook in the tutorial."), 12, Muted);
	const bool Continue = Button(s_Continue, 398, Localize("Continue"), true) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE);
	const bool Tutorial = Button(s_Tutorial, 444, Localize("Tutorial"), false);
	if(Continue || Tutorial)
	{
		Ui()->SetActiveItem(nullptr);
		Client()->RequestDDNetInfo();
		m_Popup = g_Config.m_BrIndicateFinished ? POPUP_POINTS : POPUP_NONE;
		if(Tutorial)
			JoinTutorial();
		else
			m_JoinTutorial.m_Queued = false;
	}
	const CUIRect Language{Left + Width / 2 - 75, 519, 150, 30};
	Language.Draw(Ui()->HotItem() == &s_Language ? Accent.WithAlpha(0.55f) : Panel, IGraphics::CORNER_ALL, 7);
	Ui()->DoLabel(&Language, Localize("Language"), 13, TEXTALIGN_MC);
	if(Ui()->DoButtonLogic(&s_Language, 0, &Language, BUTTONFLAG_LEFT))
		m_Popup = POPUP_LANGUAGE;
}

void CMenus::RenderSettingsMeow(CUIRect MainView)
{
	using Meow::Row;
	const Meow::CSettingsStyle Style(Ui(), Graphics(), TextRender());
	const ColorRGBA Accent = Meow::Accent();
	const ColorRGBA Soft = Meow::SOFT;
	const ColorRGBA Panel = Meow::PANEL;

	struct CTab
	{
		EMeowPage m_Page;
		const char *m_pName;
		const char *m_pIcon;
	};
	const CTab aTabs[] = {
		{EMeowPage::PROFILES, "Profiles", FontIcon::USER},
		{EMeowPage::STUDIO, "Trails & FX", FontIcon::BRUSH},
		{EMeowPage::ASSISTS, "Assists", FontIcon::GEAR},
		{EMeowPage::ESP, "ESP & Reach", FontIcon::EYE},
		{EMeowPage::MINIMAP, "Minimap", FontIcon::MAP}};
	static CButtonContainer s_aTabs[std::size(aTabs)];
	const CUIRect Nav = Row(MainView, 35, 14);
	Nav.Draw(ColorRGBA(0x161f36), IGraphics::CORNER_ALL, 7);
	const float W = Nav.w / std::size(aTabs);
	for(size_t i = 0; i < std::size(aTabs); ++i)
	{
		const auto &Tab = aTabs[i];
		const CUIRect Area{Nav.x + i * W, Nav.y, W, Nav.h};
		const bool Active = Tab.m_Page == m_MeowPage;
		const bool Hot = Ui()->HotItem() == &s_aTabs[i];
		if(Active || Hot)
			Area.Draw(Active ? Accent.WithAlpha(0.13f) : Meow::WHITE.WithAlpha(0.06f), IGraphics::CORNER_ALL, 7);
		if(Active)
			Graphics()->DrawRect(Area.x + 12, Area.y + Area.h - 2, Area.w - 24, 2, Accent, IGraphics::CORNER_ALL, 1);
		CUIRect Title = Area;
		if(W >= 118)
		{
			const float Shift = (W - TextRender()->TextWidth(14, Tab.m_pName) - 23) * 0.5f;
			Title.VSplitLeft(std::max(4.0f, Shift), nullptr, &Title);
			CUIRect Icon;
			Title.VSplitLeft(16, &Icon, &Title);
			Title.VSplitLeft(7, nullptr, &Title);
			TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
			Style.Text(Icon, Tab.m_pIcon, 13, Active ? Accent : Soft, TEXTALIGN_MC);
			TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
		}
		Style.Text(Title, Tab.m_pName, 14, Active || Hot ? Meow::WHITE : Soft, W >= 118 ? TEXTALIGN_ML : TEXTALIGN_MC);
		if(Ui()->DoButtonLogic(&s_aTabs[i], Active, &Area, BUTTONFLAG_LEFT))
			m_MeowPage = Tab.m_Page;
	}
	if(m_MeowPage == EMeowPage::STUDIO)
	{
		RenderMeowStudio(MainView);
		return;
	}

	CUIRect Left, Right;
	MainView.VSplitMid(&Left, &Right, 24);
	auto Pair = [&](const char *pA, int &A, const char *pB, int &B) {
		CUIRect ColA, ColB;
		Row(Right, 37, 6).VSplitMid(&ColA, &ColB, 6);
		Style.Toggle(ColA, pA, A);
		Style.Toggle(ColB, pB, B);
	};
	auto KeyPair = [&](const char *pA, ColorRGBA A, const char *pB, ColorRGBA B, bool Square = false) {
		CUIRect ColA, ColB;
		Row(Left, 21, 3).VSplitMid(&ColA, &ColB, 6);
		Style.Key(ColA, pA, A, Square);
		Style.Key(ColB, pB, B, Square);
	};
	if(m_MeowPage == EMeowPage::MINIMAP)
	{
		const CUIRect Caption = Row(Left, 24);
		Style.Text(Caption, "Map preview", 17);
		Style.Text(Caption, "Sample course", 12, Soft, TEXTALIGN_MR);
		const CUIRect Preview = Row(Left, std::min(188.0f, MainView.h - 261), 9);
		Preview.Draw(ColorRGBA(0x1b2846), IGraphics::CORNER_ALL, 9);
		Meow::DrawMinimapPreview(Graphics(), Ui(), Preview);
		Style.Text(Row(Left, 20, 14), "The white arrow follows your aim.", 12, Soft);
		Style.Text(Row(Left, 21), "Terrain", 15);
		KeyPair("Hookable", Meow::MAP_WALL, "No hook", Meow::MAP_NOHOOK, true);
		KeyPair("Freeze", Meow::MAP_ICE, "Death", Meow::MAP_DEATH, true);
		Left.HSplitTop(9, nullptr, &Left);
		Style.Text(Row(Left, 21), "Players", 15);
		KeyPair("In hook range", Meow::MAP_REACH, "Blocked", Meow::MAP_BLOCKED);
		KeyPair("Out of range", Meow::MAP_FAR, "Unavailable", Meow::MAP_DISABLED);
		Style.Text(Row(Left, 20), "A blue ring marks a frozen tee.", 12, Soft);

		Style.Text(Row(Right, 24), "Show minimap", 17);
		static CButtonContainer s_aMode[3], s_aPosition[2];
		const char *apModes[] = {"Off", "With ESP", "On"};
		const int Mode = g_Config.m_MeowMinimap ? 2 : g_Config.m_MeowEspRadar;
		const int Choice = Style.Options(Row(Right, 36, 5), s_aMode, apModes, Mode);
		if(Choice != Mode)
		{
			g_Config.m_MeowMinimap = Choice == 2;
			if(Choice != 2)
				g_Config.m_MeowEspRadar = Choice;
		}
		const char *apHints[] = {"Hidden even when ESP is on.", "Appears when you turn on ESP.", "Visible until disconnect, even with ESP off."};
		Style.Text(Row(Right, 20, 14), apHints[Choice], 12, Soft);
		Style.Text(Row(Right, 21), "Position", 15);
		const char *apPositions[] = {"Left", "Right"};
		g_Config.m_MeowMapRight = Style.Options(Row(Right, 35, 10), s_aPosition, apPositions, g_Config.m_MeowMapRight);
		Style.Slider(Row(Right, 26), "Map size", g_Config.m_MeowMapSize, 120, 220);
		Style.Slider(Row(Right, 26), "View width", g_Config.m_MeowMapTiles, 16, 64, " tiles");
		Style.Slider(Row(Right, 26), "Player limit", g_Config.m_MeowEspLimit, 1, 64);
		Style.Text(Row(Right, 21), "Layers", 15);
		Pair("Walls", g_Config.m_MeowMapTerrain, "Hazards", g_Config.m_MeowMapHazards);
		Pair("Grid", g_Config.m_MeowMapGrid, "Edge arrows", g_Config.m_MeowMapArrows);
		Right.HSplitTop(6, nullptr, &Right);
		static CButtonContainer s_ResetMap;
		if(Style.Button(s_ResetMap, Row(Right, 32), "Reset map layout"))
		{
			g_Config.m_MeowMapSize = 164;
			g_Config.m_MeowMapTiles = 40;
			g_Config.m_MeowMapRight = 0;
			g_Config.m_MeowMapTerrain = g_Config.m_MeowMapHazards = 1;
			g_Config.m_MeowMapGrid = g_Config.m_MeowMapArrows = 1;
		}
		return;
	}
	if(m_MeowPage == EMeowPage::ESP)
	{
		Style.Toggle(Row(Left, 42, 10), "Enable ESP", g_Config.m_MeowEsp);
		const CUIRect Preview = Row(Left, 206, 6);
		Preview.Draw(ColorRGBA(0x121c32), IGraphics::CORNER_ALL, 9);
		const vec2 Delta = Ui()->MousePos() - Preview.Center();
		const vec2 Aim = Ui()->MouseHovered(&Preview) && length(Delta) > 1 ? normalize(Delta) : direction(-0.19f);
		Ui()->ClipEnable(&Preview);
		Meow::DrawEspPreview(Graphics(), Preview, Aim);
		CTeeRenderInfo Info;
		Info.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
		Info.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
		Info.m_Size = 36;
		RenderTools()->RenderTee(CAnimState::GetIdle(), &Info, EMOTE_NORMAL, Aim, Preview.Center() + vec2(0, 3));
		if(g_Config.m_MeowEspTags)
		{
			const float R = std::min(Preview.h * 0.39f, Preview.w * 0.25f);
			const vec2 A = Preview.Center() + vec2(0.75f, -0.37f) * R;
			const vec2 B = Preview.Center() + vec2(-1.32f, 0.54f) * R;
			Style.Text({A.x - 24, A.y - 35, 54, 15}, "9.9 tiles", 11, Soft);
			Style.Text({B.x - 26, B.y + 17, 58, 15}, "16.9 tiles", 11, Soft);
		}
		Ui()->ClipDisable();
		Style.Text(Row(Left, 20, 12), "Move the cursor over the preview to aim.", 12, Soft);
		Style.Text(Row(Left, 21), "Hook status", 15);
		KeyPair("In range", Meow::MAP_REACH, "Blocked", Meow::MAP_BLOCKED);
		KeyPair("Out of range", Meow::MAP_FAR, "Unavailable", Meow::MAP_DISABLED);
		Left.HSplitTop(6, nullptr, &Left);
		Style.Key(Row(Left, 21, 4), "Weapon path", ColorRGBA(0x51d1ff));
		Style.Text(Row(Left, 22), "The hammer ring turns green on contact.", 12, Soft);

		Style.Text(Row(Right, 23), "Players", 16);
		Pair("Frames", g_Config.m_MeowEspBoxes, "Distances", g_Config.m_MeowEspTags);
		Pair("Tracers", g_Config.m_MeowEspTracers, "Edge arrows", g_Config.m_MeowEspArrows);
		Right.HSplitTop(8, nullptr, &Right);
		Style.Text(Row(Right, 23), "Reach guides", 16);
		Pair("Hook", g_Config.m_MeowEspHook, "Hammer", g_Config.m_MeowEspHammer);
		Pair("Weapon path", g_Config.m_MeowEspWeapon, "Aim cone", g_Config.m_MeowEspCone);
		Right.HSplitTop(8, nullptr, &Right);
		Style.Slider(Row(Right, 26), "Player limit", g_Config.m_MeowEspLimit, 1, 64);
		Style.Slider(Row(Right, 26, 14), "Opacity", g_Config.m_MeowEspOpacity, 30, 100, "%");
		static CButtonContainer s_Minimal, s_Full;
		CUIRect Minimal, Full;
		Row(Right, 36, 12).VSplitMid(&Minimal, &Full, 6);
		const bool Simple = Style.Button(s_Minimal, Minimal, "Reach only");
		const bool All = Style.Button(s_Full, Full, "Full ESP", true);
		if(Simple || All)
		{
			g_Config.m_MeowEsp = 1;
			g_Config.m_MeowEspBoxes = g_Config.m_MeowEspTags = !Simple;
			g_Config.m_MeowEspTracers = g_Config.m_MeowEspArrows = !Simple;
			g_Config.m_MeowEspRadar = g_Config.m_MeowEspCone = !Simple;
			g_Config.m_MeowMinimap = 0;
			g_Config.m_MeowEspWeapon = !Simple;
			g_Config.m_MeowEspHook = g_Config.m_MeowEspHammer = 1;
		}
		Style.Text(Row(Right, 20, 2), "ESP switches off when you disconnect.", 12, Soft);
		Style.Text(Row(Right, 20), "Use only where server rules allow it.", 12, ColorRGBA(0xffcb82));
		return;
	}
	if(m_MeowPage == EMeowPage::ASSISTS)
	{
		Style.Text(Row(Left, 24), "Controls", 17);
		Style.Toggle(Row(Left, 60), "Aimbot", g_Config.m_MeowAimbot, "Hold fire to aim at a visible tee.");
		Style.Toggle(Row(Left, 60), "Hook aim", g_Config.m_MeowHookAim, "Hold hook to aim within hook range.");
		Style.Toggle(Row(Left, 60), "Auto jump", g_Config.m_MeowAutoJump, "Hold jump to jump again on landing.");
		char aKey[64];
		GameClient()->m_Binds.GetKey("+meow_gap", aKey, sizeof(aKey));
		if(aKey[0] && !aKey[1])
			aKey[0] = str_uppercase(aKey[0]);
		char aHint[128];
		if(aKey[0])
			str_format(aHint, sizeof(aHint), "Hold %s to center on a vertical opening.", aKey);
		else
			str_copy(aHint, "Choose a key in Controls under Movement.");
		CUIRect Gap = Row(Left, 60, 16);
		static CButtonContainer s_Gap;
		Gap.Draw(Ui()->HotItem() == &s_Gap ? Panel : ColorRGBA(0x161f36), IGraphics::CORNER_ALL, 6);
		CUIRect Caption, Hint;
		Gap.Margin(10, &Hint);
		Hint.HSplitMid(&Caption, &Hint, 2);
		Style.Text(Caption, "Gap assist", 14);
		Style.Text(Caption, "Keybind", 12, Accent, TEXTALIGN_MR);
		Style.Text(Hint, aHint, 12, Soft);
		if(Ui()->DoButtonLogic(&s_Gap, 0, &Gap, BUTTONFLAG_LEFT))
			g_Config.m_UiSettingsPage = SETTINGS_CONTROLS;
		static CButtonContainer s_Disable;
		const bool Enabled = g_Config.m_MeowAimbot || g_Config.m_MeowHookAim || g_Config.m_MeowAutoJump || g_Config.m_MeowEsp || g_Config.m_MeowMinimap;
		if(Style.Button(s_Disable, Row(Left, 38, 13), "Turn off all assists", Enabled))
			GameClient()->m_Controls.DisableMeowAssists();
		Style.Text(Row(Left, 21, 3), "Assists switch off when you disconnect.", 12, Soft);
		Style.Text(Row(Left, 21), "Use only where automation is allowed.", 12, ColorRGBA(0xffcb82));

		Style.Text(Row(Right, 24), "Targeting", 17);
		// Show the selected angle and range with the same selector as the game.
		CUIRect Field = Row(Right, 185, 6);
		Field.Draw(ColorRGBA(0x121c32), IGraphics::CORNER_ALL, 9);
		const vec2 Origin = Field.Center();
		const vec2 Aim = Ui()->MouseHovered(&Field) ? Ui()->MousePos() - Origin : vec2(1, -0.32f);
		const float Angle = angle(Aim);
		const float Half = g_Config.m_MeowAimAngle * pi / 180.0f;
		const float Radius = 79 * std::sqrt(g_Config.m_MeowAimRange / 1200.0f);
		const vec2 aPoints[] = {vec2(43, -8), vec2(46, 39), vec2(-36, -29), vec2(-23, 18), vec2(4, -71)};
		Meow::CAimSelection Target(Aim, g_Config.m_MeowAimAngle, Radius);
		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		for(int i = 0; i < 48; ++i)
		{
			const vec2 A = direction(Angle + Half * (i / 24.0f - 1));
			const vec2 B = direction(Angle + Half * ((i + 1) / 24.0f - 1));
			Graphics()->SetColor(Accent.WithAlpha(0.24f));
			IGraphics::CFreeformItem Sector(Origin, Origin, Origin + A * Radius, Origin + B * Radius);
			Graphics()->QuadsDrawFreeform(&Sector, 1);
			Graphics()->SetColor(Accent);
			IGraphics::CFreeformItem Rim(Origin + A * (Radius - 1), Origin + B * (Radius - 1), Origin + A * Radius, Origin + B * Radius);
			Graphics()->QuadsDrawFreeform(&Rim, 1);
		}
		for(int i = 0; i < (int)std::size(aPoints); ++i)
			Target.Consider(i, aPoints[i], [] { return true; });
		for(int i = 0; i < (int)std::size(aPoints); ++i)
		{
			const vec2 P = Origin + aPoints[i];
			if(i == Target.m_Id)
			{
				Graphics()->SetColor(Accent.WithAlpha(0.38f));
				Graphics()->DrawCircle(P.x, P.y, 11, 24);
			}
			Graphics()->SetColor(i == Target.m_Id ? Accent : Soft.WithAlpha(0.56f));
			Graphics()->DrawCircle(P.x, P.y, 5, 16);
		}
		Graphics()->SetColor(1, 1, 1, 1);
		Graphics()->DrawCircle(Origin.x, Origin.y, 5, 16);
		Graphics()->QuadsEnd();
		Style.Text(Row(Right, 22, 14), "Move the cursor over the preview to test aim.", 12, Soft);
		Style.Slider(Row(Right, 26), "Aim angle", g_Config.m_MeowAimAngle, 1, 180, "°");
		Style.Slider(Row(Right, 26, 13), "Aim range", g_Config.m_MeowAimRange, 64, 1200, " units");
		Style.Toggle(Row(Right, 38), "Target marker", g_Config.m_MeowAimMarker);
		Style.Text(Row(Right, 21), "Closest to your aim wins. Walls block targeting.", 12, Soft);
		return;
	}

	Style.Text(Row(Left, 24), "Player profiles", 17);
	Style.Text(Row(Right, 24), "Appearance", 17);
	CUIRect Current = Row(Left, 88, 14);
	Current.Draw(Accent.WithAlpha(0.16f), IGraphics::CORNER_ALL, 8);
	Current.Margin(10, &Current);
	CUIRect Tee;
	Current.VSplitLeft(68, &Tee, &Current);
	CTeeRenderInfo Info;
	Info.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
	Info.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
	Info.m_Size = 52;
	RenderTools()->RenderTee(CAnimState::GetIdle(), &Info, g_Config.m_ClPlayerDefaultEyes, vec2(1, 0), Tee.Center() + vec2(0, 5));
	CUIRect Name = Row(Current, 25);
	Ui()->DoLabel(&Name, Client()->PlayerName(), 18, TEXTALIGN_ML);
	CUIRect PlayerButton, TeeButton;
	Current.VSplitMid(&PlayerButton, &TeeButton, 6);
	static CButtonContainer s_Player, s_Tee;
	if(Style.Button(s_Player, PlayerButton, "Edit player"))
	{
		m_Dummy = false;
		g_Config.m_UiSettingsPage = SETTINGS_PLAYER;
	}
	if(Style.Button(s_Tee, TeeButton, "Edit tee"))
	{
		m_Dummy = false;
		g_Config.m_UiSettingsPage = SETTINGS_TEE;
	}

	static CButtonContainer s_aSave[NUM_MEOW_PROFILES], s_aLoad[NUM_MEOW_PROFILES], s_aDelete[NUM_MEOW_PROFILES];
	for(int i = 0; i < NUM_MEOW_PROFILES; ++i)
	{
		const CMeowProfile &Profile = m_aMeowProfiles[i];
		CUIRect Slot = Row(Left, 60);
		Slot.Draw(ColorRGBA(0x161f36), IGraphics::CORNER_ALL, 7);
		Slot.VMargin(10, &Slot);
		CUIRect Number;
		Slot.VSplitLeft(27, &Number, &Slot);
		char aIndex[8];
		str_format(aIndex, sizeof(aIndex), "%02d", i + 1);
		Style.Text(Number, aIndex, 13, Accent);
		Slot.HMargin(15, &Slot);
		CUIRect Save;
		if(Profile.m_Saved)
		{
			const float ButtonWidth = std::min(76.0f, Slot.w * 0.25f);
			CUIRect Delete, Load;
			Slot.VSplitRight(26, &Slot, &Delete);
			Slot.VSplitRight(5, &Slot, nullptr);
			Slot.VSplitRight(ButtonWidth, &Slot, &Save);
			Slot.VSplitRight(5, &Slot, nullptr);
			Slot.VSplitRight(ButtonWidth, &Slot, &Load);
			Slot.VSplitRight(7, &Slot, nullptr);
			CUIRect Nick, Skin;
			Slot.HSplitMid(&Nick, &Skin, 4);
			Ui()->DoLabel(&Nick, Profile.m_aName[0] ? Profile.m_aName : Localize("Player"), 14, TEXTALIGN_ML);
			Style.Text(Skin, Profile.m_aSkin, 11, Soft);
			if(Style.Button(s_aLoad[i], Load, Localize("Apply"), true))
				LoadMeowProfile(i);
			Delete.Margin(3, &Delete);
			if(Ui()->DoButton_FontIcon(&s_aDelete[i], FontIcon::TRASH, 0, &Delete, BUTTONFLAG_LEFT))
			{
				m_PendingProfile = i;
				PopupConfirm(Localize("Delete"), Localize("Delete this profile?"), Localize("Delete"), Localize("Cancel"), &CMenus::DeleteMeowProfile);
			}
			Ui()->DoToolTip(&s_aDelete[i], &Delete, Localize("Delete"));
		}
		else
		{
			Slot.VSplitRight(90, &Slot, &Save);
			Style.Text(Slot, "Empty profile", 14, Soft);
		}
		if(Style.Button(s_aSave[i], Save, Localize("Save")))
		{
			m_PendingProfile = i;
			if(Profile.m_Saved)
				PopupConfirm(Localize("Save"), Localize("Replace this profile with the current player?"), Localize("Save"), Localize("Cancel"), &CMenus::SaveMeowProfile);
			else
				SaveMeowProfile();
		}
	}
	Style.Text(Row(Left, 22), Localize("Saves your name, clan, country, eyes and 0.6 skin."), 12, Soft);

	CUIRect Colors = Row(Right, 55, 8);
	Colors.Draw(Panel, IGraphics::CORNER_ALL, 7);
	Colors.VMargin(12, &Colors);
	static CButtonContainer s_aColors[std::size(Meow::COLORS)];
	for(int i = (int)std::size(Meow::COLORS) - 1; i >= 0; --i)
	{
		CUIRect Swatch;
		Colors.VSplitRight(33, &Colors, &Swatch);
		Swatch.HMargin(11, &Swatch);
		if(g_Config.m_MeowAccent == i || Ui()->HotItem() == &s_aColors[i])
			Swatch.Draw(ColorRGBA(1, 1, 1, 0.95f), IGraphics::CORNER_ALL, 16);
		CUIRect Color;
		Swatch.Margin(3, &Color);
		Color.Draw(Meow::COLORS[i], IGraphics::CORNER_ALL, 13);
		if(Ui()->DoButtonLogic(&s_aColors[i], 0, &Swatch, BUTTONFLAG_LEFT))
			g_Config.m_MeowAccent = i;
	}
	Style.Text(Colors, Localize("Accent color"), 14, Soft);
	Style.Toggle(Row(Right, 36, 6), "Custom background", g_Config.m_MeowTheme);
	if(g_Config.m_MeowTheme)
		Style.Toggle(Row(Right, 36, 6), "Menu animation", g_Config.m_MeowMotion);
	if(MainView.h >= 450)
		Right.HSplitTop(8, nullptr, &Right);
	Style.Text(Row(Right, 24), "In game", 17);
	Style.Toggle(Row(Right, 36, 6), Localize("Show my inputs"), g_Config.m_MeowInputs);
	char aKey[64];
	GameClient()->m_Binds.GetKey("+meow_wheel", aKey, sizeof(aKey));
	if(aKey[0] && !aKey[1])
		aKey[0] = str_uppercase(aKey[0]);
	char aWheel[128];
	str_format(aWheel, sizeof(aWheel), "%s   ·   %s", Localize("MeowClient wheel"), aKey[0] ? aKey : Localize("not bound"));
	static CButtonContainer s_Wheel;
	if(Style.Button(s_Wheel, Row(Right, 36, 14), aWheel))
		g_Config.m_UiSettingsPage = SETTINGS_CONTROLS;
	const auto Status = GameClient()->Discord()->Status();
	const CUIRect Discord = Row(Right, 24);
	Style.Text(Discord, "Discord", 17);
	if(Status == IDiscord::EStatus::UNAVAILABLE)
	{
		Style.Text(Row(Right, 20), "Discord is unavailable in this build.", 12, Soft);
		return;
	}
	const char *pStatus = "Off";
	if(g_Config.m_MeowDiscord)
	{
		if(Status == IDiscord::EStatus::INVALID_ID)
			pStatus = "Invalid application ID";
		else if(Status == IDiscord::EStatus::RETRYING)
			pStatus = "Waiting for Discord";
		else if(Status == IDiscord::EStatus::ACTIVE)
			pStatus = "Connected";
		else
			pStatus = "Connecting…";
	}
	Style.Text(Discord, pStatus, 12, Status == IDiscord::EStatus::ACTIVE ? Meow::MAP_REACH : Soft, TEXTALIGN_MR);
	Style.Toggle(Row(Right, 36, 6), "Rich Presence", g_Config.m_MeowDiscord);
	if(g_Config.m_MeowDiscord)
		Style.Toggle(Row(Right, 36, 5), "Share public map and player count", g_Config.m_MeowDiscordMap);
	Style.Text(Row(Right, 18), "Server addresses stay private.", 12, Soft);
}
