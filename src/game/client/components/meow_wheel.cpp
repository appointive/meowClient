#include "meow_wheel.h"

#include "meow.h"

#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/shared/localization.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/localization.h>

#include <cmath>

namespace
{
	struct CWheelAction
	{
		const char *m_pLabel;
		const char *m_pIcon;
		int *m_pValue;
		const char *m_pCommand;
		const char *m_pDescription;
		int m_LastStyle = 1;

		void Toggle(IConsole *pConsole)
		{
			if(m_pCommand)
				pConsole->ExecuteLine(m_pCommand, IConsole::CLIENT_ID_UNSPECIFIED);
			else if(*m_pValue)
			{
				m_LastStyle = *m_pValue;
				*m_pValue = 0;
			}
			else
				*m_pValue = m_LastStyle;
		}
	};

	CWheelAction ACTIONS[] = {
		{Localizable("Entities"), FontIcon::LAYER_GROUP, &g_Config.m_ClOverlayEntities, "toggle cl_overlay_entities 0 100", "Show collision tiles and special map tiles."},
		{Localizable("Camera"), FontIcon::CAMERA, &g_Config.m_ClDyncam, "toggle cl_dyncam 0 1", "Move the camera toward your cursor."},
		{Localizable("Tee trail"), FontIcon::BRUSH, &g_Config.m_MeowTrail, "toggle meow_trail 0 1", "Draw a colored trail behind your tee."},
		{"Pet", FontIcon::HEART, &g_Config.m_MeowBuddy, nullptr, "Let a flying pet follow your tee."},
		{Localizable("Inputs"), FontIcon::KEYBOARD, &g_Config.m_MeowInputs, "toggle meow_inputs 0 1", "Show the keys you press while playing."},
		{Localizable("Name plates"), FontIcon::USER, &g_Config.m_ClNamePlates, "toggle cl_nameplates 0 1", "Show player names above their tees."},
		{Localizable("Jump FX"), FontIcon::STAR, &g_Config.m_MeowBurst, nullptr, "Add a burst of particles when you jump."},
		{"FPS", FontIcon::VIDEO, &g_Config.m_ClShowfps, "toggle cl_showfps 0 1", "Display the frame rate in the corner."},
		{"ESP", FontIcon::EYE, &g_Config.m_MeowEsp, "toggle meow_esp 0 1", "Show your selected player and reach guides."}};
	constexpr int NUM_ACTIONS = std::size(ACTIONS);
	constexpr float STEP = 2.0f * pi / NUM_ACTIONS;
}

bool CMeowWheel::CanOpen() const
{
	return Client()->State() == IClient::STATE_ONLINE && !GameClient()->m_Menus.IsActive() &&
	       !GameClient()->m_Scoreboard.IsActive() && !GameClient()->m_Emoticon.IsActive() &&
	       !GameClient()->m_GameConsole.IsActive() && !GameClient()->m_Chat.IsActive() &&
	       !GameClient()->m_Snap.m_SpecInfo.m_Active;
}

void CMeowWheel::OnConsoleInit()
{
	Console()->Register("+meow_wheel", "", CFGFLAG_CLIENT, [](IConsole::IResult *pResult, void *pUserData) {
		auto *pSelf = static_cast<CMeowWheel *>(pUserData);
		if(pResult->GetInteger(0))
		{
			pSelf->m_Active = pSelf->CanOpen();
			return;
		}
		const int Selection = pSelf->m_Selection;
		const bool Apply = pSelf->m_Active && Selection >= 0 && pSelf->CanOpen();
		pSelf->OnReset();
		if(Apply)
			ACTIONS[Selection].Toggle(pSelf->Console()); }, this, "Hold, point to a setting and release to toggle it");
}

void CMeowWheel::OnReset()
{
	m_Active = false;
	m_Selection = -1;
	m_Cursor = vec2(0, 0);
}

bool CMeowWheel::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	if(!m_Active)
		return false;
	Ui()->ConvertMouseMove(&x, &y, CursorType);
	m_Cursor += vec2(x, y);
	if(length(m_Cursor) > 160)
		m_Cursor = normalize(m_Cursor) * 160.0f;
	m_Selection = length(m_Cursor) < 52 ? -1 : (int)((angle(m_Cursor) + 2.0f * pi + STEP / 2) / STEP) % NUM_ACTIONS;
	return true;
}

bool CMeowWheel::OnInput(const IInput::CEvent &Event)
{
	if(m_Active && (Event.m_Flags & IInput::FLAG_PRESS) && Event.m_Key == KEY_ESCAPE)
	{
		OnReset();
		return true;
	}
	return false;
}

void CMeowWheel::OnRender()
{
	if(!m_Active)
		return;
	if(!CanOpen())
	{
		OnReset();
		return;
	}

	Ui()->MapScreen();
	const vec2 Center = Ui()->Screen()->Center();
	const ColorRGBA Accent = Meow::Accent();
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(0.02f, 0.03f, 0.09f, 0.93f);
	Graphics()->DrawCircle(Center.x, Center.y, 53, 64);
	for(int i = 0; i < NUM_ACTIONS; ++i)
	{
		const bool Selected = i == m_Selection;
		const float Outer = Selected ? 174.0f : 167.0f;
		for(int j = 0; j < 20; ++j)
		{
			const vec2 A = direction(i * STEP + (j / 20.0f - 0.5f) * (STEP - 0.032f));
			const vec2 B = direction(i * STEP + ((j + 1) / 20.0f - 0.5f) * (STEP - 0.032f));
			Graphics()->SetColor(Selected ? ColorRGBA(0.20f, 0.22f, 0.38f, 0.98f) : ColorRGBA(0.035f, 0.05f, 0.14f, 0.94f));
			IGraphics::CFreeformItem Slice(Center + A * 57, Center + A * Outer, Center + B * 57, Center + B * Outer);
			Graphics()->QuadsDrawFreeform(&Slice, 1);
			if(*ACTIONS[i].m_pValue || Selected)
			{
				Graphics()->SetColor(Selected ? ColorRGBA(1, 1, 1, 1) : Accent);
				IGraphics::CFreeformItem Rim(Center + A * (Outer - 4), Center + A * Outer, Center + B * (Outer - 4), Center + B * Outer);
				Graphics()->QuadsDrawFreeform(&Rim, 1);
			}
		}
	}
	Graphics()->QuadsEnd();

	for(int i = 0; i < NUM_ACTIONS; ++i)
	{
		const vec2 At = Center + direction(i * STEP) * 112.0f;
		const CUIRect Icon{At.x - 20, At.y - 24, 40, 24};
		const CUIRect Label{At.x - 45, At.y + 5, 90, 16};
		TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
		TextRender()->TextColor(*ACTIONS[i].m_pValue ? Accent : ColorRGBA(0.73f, 0.78f, 0.90f, 1));
		Ui()->DoLabel(&Icon, ACTIONS[i].m_pIcon, 19, TEXTALIGN_MC);
		TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
		TextRender()->TextColor(TextRender()->DefaultTextColor());
		Ui()->DoLabel(&Label, Localize(ACTIONS[i].m_pLabel), 12, TEXTALIGN_MC);
	}
	const CWheelAction *pAction = m_Selection == -1 ? nullptr : &ACTIONS[m_Selection];
	const CUIRect Title{Center.x - 44, Center.y - 12, 88, 24};
	Ui()->DoLabel(&Title, pAction ? Localize(pAction->m_pLabel) : Localize("Cancel"), 14, TEXTALIGN_MC);

	const CUIRect Hint{Center.x - 159, Center.y + 188, 318, 53};
	Hint.Draw(ColorRGBA(0.035f, 0.05f, 0.14f, 0.96f), IGraphics::CORNER_ALL, 9);
	CUIRect Action, Detail;
	Hint.HMargin(5, &Action);
	Action.HSplitMid(&Action, &Detail);
	TextRender()->TextColor(Accent);
	Ui()->DoLabel(&Action, pAction ? (*pAction->m_pValue ? "Release to turn off" : "Release to turn on") : "Point at a setting", 15, TEXTALIGN_MC);
	TextRender()->TextColor(TextRender()->DefaultTextColor());
	Ui()->DoLabel(&Detail, pAction ? pAction->m_pDescription : "Release in the center or press Esc to cancel.", 13, TEXTALIGN_MC);
	RenderTools()->RenderCursor(Center + m_Cursor, 22);
}
