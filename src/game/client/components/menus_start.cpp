/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "menus_start.h"

#include "meow.h"

#include <engine/client/updater.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/serverbrowser.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <generated/client_data.h>

#include <game/client/animstate.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/localization.h>
#include <game/version.h>

#include <algorithm>
#include <cmath>

void CMenusStart::RenderScene(bool Home)
{
	const CUIRect Screen = *Ui()->Screen();
	// Crop around the cat on narrow displays and keep its eyes in frame on ultrawide.
	const float Width = std::max(Screen.w, Screen.h * 16.0f / 9.0f);
	const float Height = Width * 9.0f / 16.0f;
	Graphics()->TextureSet(g_pData->m_aImages[IMAGE_MEOW].m_Id);
	Graphics()->WrapClamp();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(1, 1, 1, 1);
	IGraphics::CQuadItem Quad((Screen.w - Width) * 0.72f, (Screen.h - Height) * 0.45f, Width, Height);
	Graphics()->QuadsDrawTL(&Quad, 1);
	Graphics()->QuadsEnd();
	Graphics()->WrapNormal();

	const ColorRGBA Navy(0.018f, 0.025f, 0.08f, 1.0f);
	if(!Home)
	{
		Screen.Draw(Navy.WithAlpha(0.62f), IGraphics::CORNER_NONE, 0);
		return;
	}

	CUIRect Shade;
	Screen.VSplitLeft(std::max(470.0f, Screen.w * 0.55f), &Shade, nullptr);
	Shade.Draw4(Navy.WithAlpha(0.78f), Navy.WithAlpha(0), Navy.WithAlpha(0.88f), Navy.WithAlpha(0), IGraphics::CORNER_NONE, 0);
	Screen.HSplitBottom(110.0f, nullptr, &Shade);
	Shade.Draw4(Navy.WithAlpha(0), Navy.WithAlpha(0), Navy.WithAlpha(0.90f), Navy.WithAlpha(0.90f), IGraphics::CORNER_NONE, 0);

	if(!g_Config.m_MeowMotion)
		return;

	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Meow::Weather(Graphics(), vec2(0, 0), vec2(Screen.w, Screen.h), Client()->LocalTime(), 1);
	Graphics()->QuadsEnd();
}

void CMenusStart::RenderStartMenu(CUIRect MainView)
{
	GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);
	if(m_ArcadeOpen)
	{
		RenderArcade();
		return;
	}
	CMenus &Menus = GameClient()->m_Menus;
	int NewPage = -1;
	const ColorRGBA Accent = Meow::Accent();
	const ColorRGBA White(1, 1, 1, 1);
	const ColorRGBA Muted(0.76f, 0.80f, 0.92f, 1);
	const ColorRGBA Ink(0.025f, 0.04f, 0.11f, 0.89f);
	const float Left = MainView.x + MainView.w * 0.055f;
	const float Right = MainView.x + MainView.w - 14.0f;
	const float Width = std::clamp(MainView.w * 0.27f, 224.0f, 284.0f);

	const ColorRGBA OldOutline = TextRender()->GetTextOutlineColor();
	TextRender()->TextOutlineColor(0, 0, 0, 0);
	auto Label = [&](const CUIRect &Area, const char *pText, float Size, ColorRGBA Color, int Align = TEXTALIGN_ML) {
		SLabelProperties Props;
		Props.SetColor(Color);
		Ui()->DoLabel(&Area, pText, Size, Align, Props);
	};
	auto Icon = [&](const CUIRect &Area, const char *pIcon, float Size, ColorRGBA Color) {
		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
		Label(Area, pIcon, Size, Color, TEXTALIGN_MC);
		TextRender()->SetRenderFlags(0);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
	};
	auto Panel = [&](const CUIRect &Area, ColorRGBA Color, bool Hot) {
		Area.Draw(Hot ? Accent : White.WithAlpha(0.22f), IGraphics::CORNER_ALL, 9.0f);
		CUIRect Inner;
		Area.Margin(0.8f, &Inner);
		Inner.Draw(Color, IGraphics::CORNER_ALL, 8.3f);
	};
	auto IconButton = [&](CButtonContainer &Id, CUIRect Area, const char *pIcon, const char *pTip, ColorRGBA Color) {
		const bool Hot = Ui()->HotItem() == &Id;
		Panel(Area, Ink, Hot);
		Icon(Area, pIcon, 14.0f, Hot ? Accent : Color);
		Ui()->DoToolTip(&Id, &Area, pTip);
		return Ui()->DoButtonLogic(&Id, 0, &Area, BUTTONFLAG_LEFT);
	};

	// Live browser status. Only report servers returned by the current browser.
	const bool Refreshing = ServerBrowser()->IsGettingServerlist();
	const int Count = ServerBrowser()->NumServers();
	const ColorRGBA Status = Refreshing ? Accent : (Count ? ColorRGBA(0.32f, 0.95f, 0.76f, 1) : Muted);
	char aStatus[96];
	if(Refreshing)
		str_copy(aStatus, Localize("Refreshing…"));
	else if(Count == 0)
		str_copy(aStatus, Localize("No servers found"));
	else
		str_format(aStatus, sizeof(aStatus), Localize("%d servers"), Count);
	const float ShortcutWidth = std::min(555.0f, Right - 270 - MainView.x);
	const CUIRect Shortcuts{Right - 258 - ShortcutWidth, 18, ShortcutWidth, 38};
	const float StatusWidth = std::min(Width, Shortcuts.x - 12 - Left);
	if(StatusWidth >= 64)
	{
		const CUIRect StatusBar{Left, 23, StatusWidth, 28};
		if(!g_Config.m_MeowTheme)
			StatusBar.Draw(Ink, IGraphics::CORNER_ALL, 8);
		Icon({Left, 23, 16, 28}, FontIcon::CIRCLE, 6, Status);
		Label({Left + 21, 23, StatusWidth - 21, 28}, aStatus, 12, Muted);
	}

	static CButtonContainer s_Arcade, s_Studio, s_Assists, s_Esp, s_Map, s_Cat;
	Panel(Shortcuts, ColorRGBA(0.042f, 0.065f, 0.145f, 0.96f), false);
	auto Shortcut = [&](CButtonContainer &Id, int Index, const char *pIcon, const char *pLabel, const char *pKey, ColorRGBA Color, const char *pHelp) {
		const float W = (Shortcuts.w - 6) / 5;
		const CUIRect Area{Shortcuts.x + 3 + W * Index, 21, W, 32};
		const bool Hot = Ui()->HotItem() == &Id;
		if(Hot)
			Area.Draw(White.WithAlpha(0.11f), IGraphics::CORNER_ALL, 6);
		if(Index > 0)
			Graphics()->DrawRect(Area.x, 28, 0.7f, 18, Muted.WithAlpha(0.22f), IGraphics::CORNER_NONE, 0);
		CUIRect Title, Key;
		Area.VMargin(7, &Title);
		Title.VSplitRight(18, &Title, &Key);
		Title.VSplitRight(4, &Title, nullptr);
		if(W >= 100)
		{
			CUIRect Symbol;
			Title.VSplitLeft(16, &Symbol, &Title);
			Title.VSplitLeft(5, nullptr, &Title);
			Icon(Symbol, pIcon, 13, Color);
		}
		Label(Title, pLabel, 13, White);
		Key.HMargin(6, &Key);
		Key.Draw(Hot ? Color : White.WithAlpha(0.12f), IGraphics::CORNER_ALL, 4);
		Label(Key, pKey, 11, Hot ? Ink : White, TEXTALIGN_MC);
		Ui()->DoToolTip(&Id, &Area, pHelp);
		return Ui()->DoButtonLogic(&Id, 0, &Area, BUTTONFLAG_LEFT);
	};
	if(Shortcut(s_Arcade, 0, FontIcon::STAR, "Arcade", "A", ColorRGBA(0xffd564), "Play Starfall, a 40-second offline game.") || CheckHotKey(KEY_A))
		OpenArcade();
	if(Shortcut(s_Studio, 1, FontIcon::BRUSH, "Trails", "B", Accent, "Choose trail colors, pets and jump effects.") || CheckHotKey(KEY_B))
		Console()->ExecuteLine("meow_settings 1", IConsole::CLIENT_ID_UNSPECIFIED);
	if(Shortcut(s_Assists, 2, FontIcon::GEAR, "Assists", "C", ColorRGBA(0xb7a6ff), "Find movement and aim controls, including gap assist.") || CheckHotKey(KEY_C))
		Console()->ExecuteLine("meow_settings 2", IConsole::CLIENT_ID_UNSPECIFIED);
	if(Shortcut(s_Esp, 3, FontIcon::EYE, "ESP", "V", ColorRGBA(0x5afad1), "Show player distances, hook reach and weapon paths.") || CheckHotKey(KEY_V))
		Console()->ExecuteLine("meow_settings 3", IConsole::CLIENT_ID_UNSPECIFIED);
	if(Shortcut(s_Map, 4, FontIcon::MAP, "Minimap", "G", ColorRGBA(0x72d9ff), "Show the minimap and adjust its size, zoom and layers.") || CheckHotKey(KEY_G))
		Console()->ExecuteLine("meow_settings 4", IConsole::CLIENT_ID_UNSPECIFIED);

	if(g_Config.m_MeowTheme)
	{
		// Track the mascot through the same aspect crop used by RenderScene.
		const CUIRect Screen = *Ui()->Screen();
		const float W = std::max(Screen.w, Screen.h * 16.0f / 9.0f);
		const float H = W * 9.0f / 16.0f;
		const CUIRect Cat{Screen.w * 0.72f - W * 0.06f, Screen.h * 0.45f - H * 0.1f, W * 0.16f, H * 0.28f};
		static float s_PetTime = -2;
		if(Ui()->DoButtonLogic(&s_Cat, 0, &Cat, BUTTONFLAG_LEFT))
			s_PetTime = Client()->LocalTime();
		const float T = Client()->LocalTime() - s_PetTime;
		if(T >= 0 && T < 1.2f)
		{
			Graphics()->TextureClear();
			Graphics()->QuadsBegin();
			for(int i = -2; i <= 2; ++i)
				Meow::Heart(Graphics(), vec2(Cat.Center().x + i * (14 + T * 22), Cat.y - 6 - T * (90 - 12 * std::abs(i))), 10 - 3 * T, Accent.WithAlpha(1 - T / 1.2f));
			Graphics()->QuadsEnd();
		}
	}

	static CButtonContainer s_Profile, s_Music, s_Quit;
	const CUIRect Profile{Right - 248, 19, 158, 36};
	const bool ProfileHot = Ui()->HotItem() == &s_Profile;
	Panel(Profile, Ink, ProfileHot);
	CTeeRenderInfo Info;
	Info.Apply(GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin));
	Info.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
	Info.m_Size = 29;
	const vec2 Pos(Profile.x + 21, Profile.Center().y + 3);
	const vec2 Look = Ui()->MousePos() - Pos;
	RenderTools()->RenderTee(CAnimState::GetIdle(), &Info, ProfileHot ? EMOTE_HAPPY : g_Config.m_ClPlayerDefaultEyes, length(Look) > 1 ? normalize(Look) : vec2(1, 0), Pos);
	Label({Profile.x + 42, Profile.y, Profile.w - 68, Profile.h}, Client()->PlayerName(), 13, White);
	const CUIRect ProfileKey{Profile.x + Profile.w - 26, 27, 18, 20};
	ProfileKey.Draw(White.WithAlpha(0.12f), IGraphics::CORNER_ALL, 4);
	Label(ProfileKey, "M", 11, White, TEXTALIGN_MC);
	Ui()->DoToolTip(&s_Profile, &Profile, "Manage profiles, skins and appearance.");
	if(Ui()->DoButtonLogic(&s_Profile, 0, &Profile, BUTTONFLAG_LEFT) || CheckHotKey(KEY_M))
	{
		Console()->ExecuteLine("meow_settings", IConsole::CLIENT_ID_UNSPECIFIED);
	}
	if(IconButton(s_Music, {Right - 81, 19, 36, 36}, FontIcon::MUSIC, Localize("Play background music"), g_Config.m_SndMusic && g_Config.m_SndEnable ? Accent : Muted))
	{
		if(g_Config.m_SndEnable)
			Console()->ExecuteLine("toggle snd_enable_music 0 1", IConsole::CLIENT_ID_UNSPECIFIED);
		else
		{
			g_Config.m_UiSettingsPage = CMenus::SETTINGS_SOUND;
			NewPage = CMenus::PAGE_SETTINGS;
		}
	}
	if(IconButton(s_Quit, {Right - 36, 19, 36, 36}, FontIcon::POWER_OFF, Localize("Quit"), White) || Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE) || CheckHotKey(KEY_Q))
		Menus.ShowQuitPopup();

	Graphics()->TextureSet(g_pData->m_aImages[IMAGE_MEOW_LOGO].m_Id);
	Graphics()->WrapClamp();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(1, 1, 1, 1);
	IGraphics::CQuadItem Logo(Left - 3, 83 + (284 - Width) / 6, Width + 6, (Width + 6) / 3);
	Graphics()->QuadsDrawTL(&Logo, 1);
	Graphics()->QuadsEnd();
	Graphics()->WrapNormal();

	auto Action = [&](CButtonContainer &Id, CUIRect Area, const char *pIcon, const char *pLabel, const char *pKey, bool Primary = false, bool Highlight = false) {
		const bool Hot = Ui()->HotItem() == &Id;
		const ColorRGBA Dark(0.055f, 0.065f, 0.15f, 1);
		if(Primary)
		{
			CUIRect Glow;
			Area.Margin(-3.0f, &Glow);
			Glow.Draw(Accent.WithAlpha(Hot ? 0.4f : 0.16f), IGraphics::CORNER_ALL, 12);
			Area.Draw(Hot ? White : Accent, IGraphics::CORNER_ALL, 9);
		}
		else if(Hot)
			Area.Draw(White.WithAlpha(0.10f), IGraphics::CORNER_ALL, 7);
		CUIRect Symbol, Text, Key;
		Area.VSplitLeft(g_Config.m_ClShowStartMenuImages ? 48.0f : 16.0f, &Symbol, &Text);
		if(g_Config.m_ClShowStartMenuImages)
			Icon(Symbol, pIcon, Primary ? 20 : 15, Primary ? Dark : (Hot || Highlight ? Accent : Muted));
		Text.VSplitRight(13.0f, &Text, nullptr);
		Text.VSplitRight(Primary ? 48.0f : 21.0f, &Text, &Key);
		Text.VSplitRight(6, &Text, nullptr);
		Key.HMargin((Key.h - 20) * 0.5f, &Key);
		Key.Draw(Primary ? Dark.WithAlpha(0.14f) : White.WithAlpha(0.09f), IGraphics::CORNER_ALL, 4);
		Label(Key, pKey, Primary ? 10 : 11, Primary ? Dark : Muted, TEXTALIGN_MC);
		if(Primary)
		{
			CUIRect Detail;
			Text.HMargin(5, &Text);
			Text.HSplitBottom(17, &Text, &Detail);
			Label(Text, pLabel, 20, Dark);
			Label(Detail, "Browse servers", 12, Dark);
		}
		else
			Label(Text, pLabel, 16, White);
		return Ui()->DoButtonLogic(&Id, 0, &Area, BUTTONFLAG_LEFT);
	};

	static CButtonContainer s_Play, s_Favorites, s_Demos, s_Editor, s_Local, s_Stop, s_Settings;
	if(Action(s_Play, {Left, 202, Width, 53}, FontIcon::PLAY, Localize("Play", "Start menu"), Localize("Enter"), true) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER) || CheckHotKey(KEY_P))
		NewPage = g_Config.m_UiPage >= CMenus::PAGE_INTERNET && g_Config.m_UiPage <= CMenus::PAGE_FAVORITE_COMMUNITY_5 ? g_Config.m_UiPage : CMenus::PAGE_INTERNET;

	Panel({Left - 3, 265, Width + 6, 243}, ColorRGBA(0.043f, 0.065f, 0.15f, 0.93f), false);
	for(int i = 0; i < 4; ++i)
		Graphics()->DrawRect(Left + 16, 313 + 49 * i, Width - 32, 1, Muted.WithAlpha(0.14f), IGraphics::CORNER_NONE, 0);
	if(Action(s_Favorites, {Left, 268, Width, 41}, FontIcon::STAR, "Favorite servers", "F") || CheckHotKey(KEY_F))
		NewPage = CMenus::PAGE_FAVORITES;
	if(Action(s_Demos, {Left, 317, Width, 41}, FontIcon::CLAPPERBOARD, "Watch demos", "D") || CheckHotKey(KEY_D))
		NewPage = CMenus::PAGE_DEMOS;
	if(Action(s_Editor, {Left, 366, Width, 41}, FontIcon::PEN_TO_SQUARE, "Map editor", "E", false, GameClient()->Editor()->HasUnsavedData()) || CheckHotKey(KEY_E))
	{
		g_Config.m_ClEditor = 1;
		Input()->MouseModeRelative();
	}
	CUIRect Local{Left, 415, Width, 41};
	if(GameClient()->m_LocalServer.IsServerRunning())
	{
		CUIRect Stop;
		Local.VSplitRight(49, &Local, &Stop);
		Stop.VSplitLeft(8, nullptr, &Stop);
		if(Action(s_Local, Local, FontIcon::RIGHT_TO_BRACKET, "Join local server", "J", false, true) || CheckHotKey(KEY_J))
			GameClient()->m_LocalServer.Connect();
		if(IconButton(s_Stop, Stop, FontIcon::STOP, Localize("Stop server"), Accent) || CheckHotKey(KEY_R))
			GameClient()->m_LocalServer.KillServer();
	}
	else if(Action(s_Local, Local, FontIcon::NETWORK_WIRED, "Start local server", "R") || CheckHotKey(KEY_R))
		GameClient()->m_LocalServer.RunServer({});
	if(Action(s_Settings, {Left, 464, Width, 41}, FontIcon::GEAR, Localize("Settings"), "S") || CheckHotKey(KEY_S))
		NewPage = CMenus::PAGE_SETTINGS;

	static CButtonContainer s_Guide, s_Title;
	auto MenuLink = [&](CButtonContainer &Id, CUIRect Area, const char *pIcon, const char *pText, const char *pKey, const char *pHelp) {
		const bool Hot = Ui()->HotItem() == &Id;
		Area.Draw(Hot ? Ink : Ink.WithAlpha(0.76f), IGraphics::CORNER_ALL, 7);
		CUIRect Symbol, Text, Key;
		Area.VMargin(7, &Text);
		Text.VSplitLeft(20, &Symbol, &Text);
		Text.VSplitRight(19, &Text, &Key);
		Key.HMargin(5, &Key);
		Icon(Symbol, pIcon, 12, Hot ? Accent : Muted);
		Label(Text, pText, 13, Hot ? White : Muted, TEXTALIGN_MC);
		Key.Draw(White.WithAlpha(0.12f), IGraphics::CORNER_ALL, 4);
		Label(Key, pKey, 11, White, TEXTALIGN_MC);
		Ui()->DoToolTip(&Id, &Area, pHelp);
		return Ui()->DoButtonLogic(&Id, 0, &Area, BUTTONFLAG_LEFT);
	};
	CUIRect Guide, Title;
	CUIRect{Left, 512, Width, 30}.VSplitLeft(Width * 0.56f, &Guide, &Title);
	Title.VSplitLeft(5, nullptr, &Title);
	if(MenuLink(s_Guide, Guide, FontIcon::MAGNIFYING_GLASS, "Quick guide", "K", "Search for a setting and jump to its menu.") || CheckHotKey(KEY_K))
		Console()->ExecuteLine("meow_settings 5", IConsole::CLIENT_ID_UNSPECIFIED);
	if(MenuLink(s_Title, Title, FontIcon::STAR, "Title", "Y", "Write a title and animate its colors above your tee.") || CheckHotKey(KEY_Y))
		Console()->ExecuteLine("meow_settings 6", IConsole::CLIENT_ID_UNSPECIFIED);

	static CButtonContainer s_News, s_Tutorial, s_Learn, s_Website, s_Discord, s_Console;
	float X = Left;
	auto Link = [&](CButtonContainer &Id, const char *pIcon, const char *pTitle, bool Highlight = false) {
		const float ItemWidth = std::min(TextRender()->TextWidth(12, pTitle) + 24, (Right - Left - 166) / 5);
		const CUIRect Area{X, 547, ItemWidth, 32};
		X += ItemWidth + 12;
		const ColorRGBA Color = Ui()->HotItem() == &Id || Highlight ? Accent : Muted;
		Icon({Area.x, Area.y, 15, Area.h}, pIcon, 11, Color);
		Label({Area.x + 21, Area.y, Area.w - 21, Area.h}, pTitle, 12, Color);
		return Ui()->DoButtonLogic(&Id, 0, &Area, BUTTONFLAG_LEFT);
	};
	if(Link(s_News, FontIcon::NEWSPAPER, Localize("News"), g_Config.m_UiUnreadNews) || CheckHotKey(KEY_N))
		NewPage = CMenus::PAGE_NEWS;
	if(Link(s_Tutorial, FontIcon::FLAG_CHECKERED, Localize("Tutorial")) || CheckHotKey(KEY_T))
		Menus.JoinTutorial();
	if(Link(s_Learn, FontIcon::QUESTION, Localize("Learn")))
		Client()->ViewLink(Localize("https://wiki.ddnet.org/"));
	if(Link(s_Discord, FontIcon::COMMENT, Localize("Discord")))
		Client()->ViewLink(Localize("https://ddnet.org/discord"));
	if(Link(s_Website, FontIcon::EARTH_AMERICAS, Localize("Website")))
		Client()->ViewLink("https://ddnet.org/");
	Label({Right - 132, 547, 88, 32}, "DDNet " GAME_RELEASE_VERSION, 11, Muted, TEXTALIGN_MR);
	if(IconButton(s_Console, {Right - 32, 547, 32, 32}, FontIcon::TERMINAL, Localize("Console"), Muted))
		GameClient()->m_GameConsole.Toggle(CGameConsole::CONSOLETYPE_LOCAL);
	TextRender()->TextOutlineColor(OldOutline);

#if defined(CONF_AUTOUPDATE) || defined(CONF_INFORM_UPDATE)
	CUIRect VersionUpdate{Right - 335, 507, 335, 24};
#endif

#if defined(CONF_AUTOUPDATE)
	CUIRect UpdateButton;
	VersionUpdate.VSplitRight(100.0f, &VersionUpdate, &UpdateButton);
	VersionUpdate.VSplitRight(10.0f, &VersionUpdate, nullptr);

	char aBuf[128];
	const IUpdater::EUpdaterState State = Updater()->GetCurrentState();
	const bool NeedUpdate = str_comp(Client()->LatestVersion(), "0");

	if(State == IUpdater::CLEAN && NeedUpdate)
	{
		static CButtonContainer s_VersionUpdate;
		if(GameClient()->m_Menus.DoButton_Menu(&s_VersionUpdate, Localize("Update now"), 0, &UpdateButton, BUTTONFLAG_LEFT, 0, IGraphics::CORNER_ALL, 5.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
		{
			Updater()->InitiateUpdate();
		}
	}
	else if(State == IUpdater::NEED_RESTART)
	{
		static CButtonContainer s_VersionUpdate;
		if(GameClient()->m_Menus.DoButton_Menu(&s_VersionUpdate, Localize("Restart"), 0, &UpdateButton, BUTTONFLAG_LEFT, 0, IGraphics::CORNER_ALL, 5.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
		{
			Client()->Restart();
		}
	}
	else if(State >= IUpdater::GETTING_MANIFEST && State < IUpdater::NEED_RESTART)
	{
		Ui()->RenderProgressBar(UpdateButton, Updater()->GetCurrentPercent() / 100.0f);
	}

	if(State == IUpdater::CLEAN && NeedUpdate)
	{
		str_format(aBuf, sizeof(aBuf), Localize("DDNet %s is out!"), Client()->LatestVersion());
		TextRender()->TextColor(1.0f, 0.4f, 0.4f, 1.0f);
	}
	else if(State == IUpdater::CLEAN)
	{
		aBuf[0] = '\0';
	}
	else if(State >= IUpdater::GETTING_MANIFEST && State < IUpdater::NEED_RESTART)
	{
		char aCurrentFile[64];
		Updater()->GetCurrentFile(aCurrentFile, sizeof(aCurrentFile));
		str_format(aBuf, sizeof(aBuf), Localize("Downloading %s:"), aCurrentFile);
	}
	else if(State == IUpdater::FAIL)
	{
		str_copy(aBuf, Localize("Update failed! Check log…"));
		TextRender()->TextColor(1.0f, 0.4f, 0.4f, 1.0f);
	}
	else if(State == IUpdater::NEED_RESTART)
	{
		str_copy(aBuf, Localize("DDNet Client updated!"));
		TextRender()->TextColor(1.0f, 0.4f, 0.4f, 1.0f);
	}
	Ui()->DoLabel(&VersionUpdate, aBuf, 14.0f, TEXTALIGN_ML);
	TextRender()->TextColor(TextRender()->DefaultTextColor());
#elif defined(CONF_INFORM_UPDATE)
	if(str_comp(Client()->LatestVersion(), "0") != 0)
	{
		CUIRect DownloadButton;
		VersionUpdate.VSplitRight(100.0f, &VersionUpdate, &DownloadButton);
		VersionUpdate.VSplitRight(10.0f, &VersionUpdate, nullptr);

		static CButtonContainer s_DownloadButton;
		if(GameClient()->m_Menus.DoButton_Menu(&s_DownloadButton, Localize("Download"), 0, &DownloadButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_ALL, 5.0f, 0.0f, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f)))
		{
			Client()->ViewLink("https://ddnet.org/downloads/");
		}

		char aBuf[64];
		str_format(aBuf, sizeof(aBuf), Localize("DDNet %s is out!"), Client()->LatestVersion());
		SLabelProperties UpdateLabelProps;
		UpdateLabelProps.SetColor(ColorRGBA(1.0f, 0.4f, 0.4f, 1.0f));
		Ui()->DoLabel(&VersionUpdate, aBuf, 14.0f, TEXTALIGN_ML, UpdateLabelProps);
	}
#endif

	if(NewPage != -1)
	{
		GameClient()->m_Menus.SetShowStart(false);
		GameClient()->m_Menus.SetMenuPage(NewPage);
	}
}

bool CMenusStart::CheckHotKey(int Key) const
{
	return !Input()->ShiftIsPressed() && !Input()->ModifierIsPressed() && !Input()->AltIsPressed() && // no modifier
	       Input()->KeyPress(Key) &&
	       !GameClient()->m_GameConsole.IsActive();
}
