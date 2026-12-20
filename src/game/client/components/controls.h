/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_CLIENT_COMPONENTS_CONTROLS_H
#define GAME_CLIENT_COMPONENTS_CONTROLS_H
#include "meow_assists.h"

#include <base/vmath.h>

#include <engine/client.h>
#include <engine/console.h>

#include <generated/protocol.h>

#include <game/client/component.h>

class CControls : public CComponent
{
public:
	float GetMinMouseDistance() const;
	float GetMaxMouseDistance() const;

	enum class EMouseInputType
	{
		ABSOLUTE,
		RELATIVE,
		AUTOMATED,
	};

	bool m_aMouseOnAction[NUM_DUMMIES];
	vec2 m_aMousePos[NUM_DUMMIES];
	vec2 m_aMousePosOnAction[NUM_DUMMIES];
	vec2 m_aTargetPos[NUM_DUMMIES];

	EMouseInputType m_aMouseInputType[NUM_DUMMIES];

	int m_aAmmoCount[NUM_WEAPONS];

	int64_t m_LastSendTime;
	CNetObj_PlayerInput m_aInputData[NUM_DUMMIES];
	CNetObj_PlayerInput m_aLastData[NUM_DUMMIES];
	int m_aInputDirectionLeft[NUM_DUMMIES];
	int m_aInputDirectionRight[NUM_DUMMIES];
	int m_aShowHookColl[NUM_DUMMIES];

	CControls();
	int Sizeof() const override { return sizeof(*this); }

	void OnReset() override;
	void OnStateChange(int NewState, int OldState) override;
	int MeowTarget() const;
	int StickyTarget() const { return m_StickyHook.Target(); }
	vec2 MeowAimDirection() const { return m_MeowAimDirection; }
	vec2 MeowImpact() const { return m_MeowImpact; }
	void DisableMeowAssists();
	bool GapHeld() const;
	vec2 GapCenter() const { return m_GapCenter; }
	int GapWidth() const { return m_GapWidth; }
	bool GapAligned() const { return m_GapAligned; }
	void OnRender() override;
	void OnMessage(int MsgType, void *pRawMsg) override;
	bool OnCursorMove(float x, float y, IInput::ECursorType CursorType) override;
	void OnConsoleInit() override;
	virtual void OnPlayerDeath();

	int SnapInput(int *pData);
	void ClampMousePos();
	void ResetInput(int Dummy);

private:
	std::optional<Meow::CAimSolution> FindMeowShot(int TargetId, vec2 Origin, bool Hook, int Weapon, float Range);
	void ApplyMeowAssists(CNetObj_PlayerInput &Input);
	void ReleaseGap();
	void ApplyGap(CNetObj_PlayerInput &Input, int LocalId);
	int m_GapDummy = -1;
	vec2 m_GapCenter = vec2(0, 0);
	int m_GapWidth = 0;
	bool m_GapAligned = false;
	Meow::CStickyHook m_StickyHook;
	Meow::CAutoJump m_aAutoJump[NUM_DUMMIES];
	int m_MeowTarget = -1;
	int m_MeowDummy = -1;
	vec2 m_MeowAimDirection = vec2(0, 0);
	vec2 m_MeowImpact = vec2(0, 0);
	static void ConKeyInputState(IConsole::IResult *pResult, void *pUserData);
	static void ConKeyInputCounter(IConsole::IResult *pResult, void *pUserData);
	static void ConKeyInputSet(IConsole::IResult *pResult, void *pUserData);
	static void ConKeyInputNextPrevWeapon(IConsole::IResult *pResult, void *pUserData);
	static void ConTpToCursor(IConsole::IResult *pResult, void *pUserData);
	static void ConTpDummyToCursor(IConsole::IResult *pResult, void *pUserData);
	vec2 CursorWorldPos() const;
	void SendPracticeTeleportToCursor(int Conn);
};
#endif
