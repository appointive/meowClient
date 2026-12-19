#include "menus.h"
#include "meow.h"
#include "meow_esp.h"

#include <base/str.h>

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
		pMenus->m_MeowPage = static_cast<EMeowPage>(pResult->NumArguments() ? std::clamp(pResult->GetInteger(0), 0, 3) : 0);
		pMenus->SetActive(true);
		g_Config.m_UiSettingsPage = SETTINGS_MEOW; }, this, "Open profiles (0), Effects Studio (1), Assists (2) or ESP (3)");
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
	if(m_MeowPage == EMeowPage::STUDIO)
	{
		RenderMeowStudio(MainView);
		return;
	}
	const ColorRGBA Accent = Meow::Accent();
	const ColorRGBA Soft(0.75f, 0.79f, 0.91f, 1);
	const ColorRGBA Panel(0.16f, 0.19f, 0.33f, 0.55f);
	auto Label = [&](const CUIRect &Area, const char *pText, float Size, ColorRGBA Color) {
		SLabelProperties Props;
		Props.SetColor(Color);
		Ui()->DoLabel(&Area, pText, Size, TEXTALIGN_ML, Props);
	};
	auto Row = [](CUIRect &Column, float Height, float Gap = 8.0f) {
		CUIRect Line;
		Column.HSplitTop(Height, &Line, &Column);
		Column.HSplitTop(Gap, nullptr, &Column);
		return Line;
	};
	auto Button = [&](CButtonContainer &Id, CUIRect Area, const char *pText, bool Primary = false) {
		const bool Hot = Ui()->HotItem() == &Id;
		Area.Draw(Primary || Hot ? Accent.WithAlpha(Hot ? 0.85f : 0.55f) : ColorRGBA(1, 1, 1, 0.11f), IGraphics::CORNER_ALL, 5);
		CUIRect Text;
		Area.VMargin(5, &Text);
		Ui()->DoLabel(&Text, pText, 12, TEXTALIGN_MC);
		return Ui()->DoButtonLogic(&Id, 0, &Area, BUTTONFLAG_LEFT);
	};
	auto Toggle = [&](CUIRect &Column, const char *pLabel, int &Value) {
		const CUIRect Area = Row(Column, 39);
		Area.Draw(Ui()->HotItem() == &Value ? Accent.WithAlpha(0.22f) : Panel, IGraphics::CORNER_ALL, 7);
		CUIRect Text, Track;
		Area.VMargin(12, &Text);
		Text.VSplitRight(36, &Text, &Track);
		Track.HMargin(10, &Track);
		Track.Draw(Value ? Accent : Soft.WithAlpha(0.24f), IGraphics::CORNER_ALL, 9.5f);
		Graphics()->DrawRect(Track.x + (Value ? 19 : 2), Track.y + 2, 15, 15, ColorRGBA(1, 1, 1, 1), IGraphics::CORNER_ALL, 7.5f);
		Text.VSplitRight(8, &Text, nullptr);
		Ui()->DoLabel(&Text, pLabel, 14, TEXTALIGN_ML);
		if(Ui()->DoButtonLogic(&Value, Value, &Area, BUTTONFLAG_LEFT))
			Value ^= 1;
	};

	CUIRect Left, Right;
	MainView.VSplitMid(&Left, &Right, 22);
	if(m_MeowPage == EMeowPage::ESP)
	{
		Label(Row(Left, 35, 14), "ESP & Reach", 23, Accent);
		CUIRect Title = Row(Right, 35, 14), Back;
		Title.VSplitRight(116, &Title, &Back);
		Label(Title, "Display", 21, Accent);
		static CButtonContainer s_Back, s_Minimal, s_Full;
		if(Button(s_Back, Back, "Back to assists"))
			m_MeowPage = EMeowPage::ASSISTS;
		Toggle(Left, "Enable ESP", g_Config.m_MeowEsp);
		const CUIRect Preview = Row(Left, 209, 10);
		Preview.Draw(ColorRGBA(0.03f, 0.05f, 0.14f, 0.96f), IGraphics::CORNER_ALL, 9);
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
			Label({A.x - 24, A.y - 35, 54, 15}, "9.9 tiles", 11, Soft);
			Label({B.x - 26, B.y + 17, 58, 15}, "16.9 tiles", 11, Soft);
		}
		Ui()->ClipDisable();
		Label(Row(Left, 18, 12), "Preview   /   Move your cursor to aim", 12, Soft);
		auto Key = [&](const char *pText, ColorRGBA Color) {
			CUIRect Line = Row(Left, 19, 3);
			Graphics()->DrawRect(Line.x + 2, Line.y + 5, 9, 9, Color, IGraphics::CORNER_ALL, 4.5f);
			Line.VSplitLeft(20, nullptr, &Line);
			Label(Line, pText, 12, Soft);
		};
		Key("In hook range   /   Hammer contact", ColorRGBA(0.21f, 1, 0.76f));
		Key("Blocked hook   /   Hammer area", ColorRGBA(1, 0.79f, 0.29f));
		Key("Outside hook range", ColorRGBA(1, 0.35f, 0.59f));
		Key("Weapon path   /   Frozen radar marker", ColorRGBA(0.32f, 0.82f, 1));
		Key("Player hook unavailable", ColorRGBA(0.68f, 0.72f, 0.82f));

		auto Pair = [&](const char *pA, int &A, const char *pB, int &B) {
			CUIRect ColA, ColB;
			Row(Right, 39).VSplitMid(&ColA, &ColB, 6);
			Toggle(ColA, pA, A);
			Toggle(ColB, pB, B);
		};
		Pair("Frames", g_Config.m_MeowEspBoxes, "Distances", g_Config.m_MeowEspTags);
		Pair("Tracers", g_Config.m_MeowEspTracers, "Edge arrows", g_Config.m_MeowEspArrows);
		Pair("Radar", g_Config.m_MeowEspRadar, "Aim cone", g_Config.m_MeowEspCone);
		Pair("Hook reach", g_Config.m_MeowEspHook, "Hammer", g_Config.m_MeowEspHammer);
		Toggle(Right, "Weapon trajectory", g_Config.m_MeowEspWeapon);
		CUIRect Limit = Row(Right, 28, 12);
		Ui()->DoScrollbarOption(&g_Config.m_MeowEspLimit, &g_Config.m_MeowEspLimit, &Limit, "Nearest players", 1, 64);
		CUIRect Opacity = Row(Right, 28, 16);
		Ui()->DoScrollbarOption(&g_Config.m_MeowEspOpacity, &g_Config.m_MeowEspOpacity, &Opacity, "Opacity (%)", 30, 100);
		CUIRect Minimal, Full;
		Row(Right, 36, 12).VSplitMid(&Minimal, &Full, 6);
		const bool Simple = Button(s_Minimal, Minimal, "Reach only");
		const bool All = Button(s_Full, Full, "Full ESP", true);
		if(Simple || All)
		{
			g_Config.m_MeowEsp = 1;
			g_Config.m_MeowEspBoxes = g_Config.m_MeowEspTags = !Simple;
			g_Config.m_MeowEspTracers = g_Config.m_MeowEspArrows = !Simple;
			g_Config.m_MeowEspRadar = g_Config.m_MeowEspCone = !Simple;
			g_Config.m_MeowEspWeapon = !Simple;
			g_Config.m_MeowEspHook = g_Config.m_MeowEspHammer = 1;
		}
		Label(Row(Right, 20, 3), "ESP switches off when you disconnect.", 12, Soft);
		Label(Row(Right, 20), "Use only where server rules allow it.", 12, ColorRGBA(1, 0.79f, 0.46f));
		return;
	}
	if(m_MeowPage == EMeowPage::ASSISTS)
	{
		Label(Row(Left, 35, 14), "Assists", 23, Accent);
		CUIRect Title = Row(Right, 35, 14), Back;
		Title.VSplitRight(116, &Title, &Back);
		Label(Title, "Targeting", 21, Accent);
		static CButtonContainer s_Back, s_Disable;
		if(Button(s_Back, Back, "Back to profiles"))
			m_MeowPage = EMeowPage::PROFILES;
		Toggle(Left, "Aimbot", g_Config.m_MeowAimbot);
		Label(Row(Left, 20, 17), "Hold fire to aim at a visible tee.", 13, Soft);
		Toggle(Left, "Hook aim", g_Config.m_MeowHookAim);
		Label(Row(Left, 20, 17), "Hold hook to aim within hook range.", 13, Soft);
		Toggle(Left, "Auto jump", g_Config.m_MeowAutoJump);
		Label(Row(Left, 20, 17), "Hold jump to jump again on landing.", 13, Soft);
		const bool Enabled = g_Config.m_MeowAimbot || g_Config.m_MeowHookAim || g_Config.m_MeowAutoJump || g_Config.m_MeowEsp;
		if(Button(s_Disable, Row(Left, 38), "Turn off all assists", Enabled))
			CControls::DisableMeowAssists();
		Label(Row(Left, 23), "Assists switch off when you disconnect.", 13, Soft);
		Label(Row(Left, 23), "Use only where automation is allowed.", 13, ColorRGBA(1, 0.79f, 0.46f));
		static CButtonContainer s_Esp;
		if(Button(s_Esp, Row(Left, 36), "ESP & Reach   (V)", true))
			m_MeowPage = EMeowPage::ESP;

		// Show the selected angle and range with the same selector as the game.
		CUIRect Field = Row(Right, 185, 13);
		Field.Draw(ColorRGBA(0.03f, 0.05f, 0.14f, 0.96f), IGraphics::CORNER_ALL, 9);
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
		Label(Row(Right, 22), "Move the cursor over the preview to test aim.", 12, Soft);
		CUIRect AngleBar = Row(Right, 26, 13);
		Ui()->DoScrollbarOption(&g_Config.m_MeowAimAngle, &g_Config.m_MeowAimAngle, &AngleBar, "Angle (degrees)", 1, 180);
		CUIRect RangeBar = Row(Right, 26, 13);
		Ui()->DoScrollbarOption(&g_Config.m_MeowAimRange, &g_Config.m_MeowAimRange, &RangeBar, "Range (units)", 64, 1200);
		Toggle(Right, "Target marker", g_Config.m_MeowAimMarker);
		Label(Row(Right, 21), "Closest to your aim wins. Walls block targeting.", 12, Soft);
		return;
	}
	Label(Row(Left, 35, 14), Localize("Player profiles"), 22, Accent);
	CUIRect Title = Row(Right, 35, 14), Studio;
	Title.VSplitRight(116, &Title, &Studio);
	Label(Title, Localize("Appearance"), 22, Accent);
	static CButtonContainer s_Studio;
	if(Button(s_Studio, Studio, "Effects Studio", true))
		m_MeowPage = EMeowPage::STUDIO;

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
	if(Button(s_Player, PlayerButton, Localize("Player")))
	{
		m_Dummy = false;
		g_Config.m_UiSettingsPage = SETTINGS_PLAYER;
	}
	if(Button(s_Tee, TeeButton, Localize("Tee")))
	{
		m_Dummy = false;
		g_Config.m_UiSettingsPage = SETTINGS_TEE;
	}

	static CButtonContainer s_aSave[NUM_MEOW_PROFILES], s_aLoad[NUM_MEOW_PROFILES], s_aDelete[NUM_MEOW_PROFILES];
	for(int i = 0; i < NUM_MEOW_PROFILES; ++i)
	{
		const CMeowProfile &Profile = m_aMeowProfiles[i];
		CUIRect Slot = Row(Left, 66);
		Slot.Draw(Panel, IGraphics::CORNER_ALL, 7);
		Slot.VMargin(10, &Slot);
		CUIRect Number;
		Slot.VSplitLeft(27, &Number, &Slot);
		char aIndex[8];
		str_format(aIndex, sizeof(aIndex), "%02d", i + 1);
		Label(Number, aIndex, 13, Accent);
		Slot.HMargin(18, &Slot);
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
			Label(Skin, Profile.m_aSkin, 11, Soft);
			if(Button(s_aLoad[i], Load, Localize("Apply"), true))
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
			Label(Slot, Localize("Empty slot"), 14, Soft);
		}
		if(Button(s_aSave[i], Save, Localize("Save")))
		{
			m_PendingProfile = i;
			if(Profile.m_Saved)
				PopupConfirm(Localize("Save"), Localize("Replace this profile with the current player?"), Localize("Save"), Localize("Cancel"), &CMenus::SaveMeowProfile);
			else
				SaveMeowProfile();
		}
	}
	Label(Row(Left, 22), Localize("Saves your name, clan, country, eyes and 0.6 skin."), 12, Soft);

	CUIRect Colors = Row(Right, 55, 12);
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
	Label(Colors, Localize("Accent color"), 14, Soft);
	Toggle(Right, Localize("MeowClient background"), g_Config.m_MeowTheme);
	if(g_Config.m_MeowTheme)
		Toggle(Right, "Menu animation", g_Config.m_MeowMotion);
	Label(Row(Right, 44), Localize("Game"), 19, Accent);
	Toggle(Right, Localize("Tee trail"), g_Config.m_MeowTrail);
	if(g_Config.m_MeowTrail)
	{
		CUIRect Duration = Row(Right, 23);
		Ui()->DoScrollbarOption(&g_Config.m_MeowTrailDuration, &g_Config.m_MeowTrailDuration, &Duration, Localize("Duration (ms)"), 80, 600);
	}
	Toggle(Right, Localize("Show my inputs"), g_Config.m_MeowInputs);
	char aKey[64];
	GameClient()->m_Binds.GetKey("+meow_wheel", aKey, sizeof(aKey));
	char aWheel[128];
	str_format(aWheel, sizeof(aWheel), "%s   ·   %s", Localize("MeowClient wheel"), aKey[0] ? aKey : Localize("not bound"));
	static CButtonContainer s_Wheel;
	if(Button(s_Wheel, Row(Right, 32), aWheel))
		g_Config.m_UiSettingsPage = SETTINGS_CONTROLS;
	static CButtonContainer s_Assists;
	if(Button(s_Assists, Row(Right, 32), "Assists"))
		m_MeowPage = EMeowPage::ASSISTS;
}
