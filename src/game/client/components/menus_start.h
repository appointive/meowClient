/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_CLIENT_COMPONENTS_MENUS_START_H
#define GAME_CLIENT_COMPONENTS_MENUS_START_H

#include "meow_arcade.h"

#include <game/client/component.h>
#include <game/client/ui_rect.h>

class CMenusStart : public CComponentInterfaces
{
public:
	void RenderScene(bool Home);
	void RenderStartMenu(CUIRect MainView);
	void OpenArcade();
	void CloseArcade() { m_ArcadeOpen = false; }
	bool IsArcadeOpen() const { return m_ArcadeOpen; }

private:
	void RenderArcade();
	bool m_ArcadeOpen = false;
	bool m_Paused = false;
	float m_LastFrame = 0;
	float m_LastMouseX = 0;
	float m_TargetX = 0;
	int m_PreviousBest = 0;
	CStarfall m_Arcade;
	bool CheckHotKey(int Key) const;
};

#endif
