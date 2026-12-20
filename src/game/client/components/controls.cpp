/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "controls.h"
#include "meow_aim.h"
#include "meow_gap.h"
#include "meow_minimap.h"

#include <base/dbg.h>
#include <base/mem.h>
#include <base/time.h>
#include <base/vmath.h>

#include <engine/client.h>
#include <engine/shared/config.h>

#include <generated/protocol.h>

#include <game/client/components/camera.h>
#include <game/client/components/chat.h>
#include <game/client/components/menus.h>
#include <game/client/components/scoreboard.h>
#include <game/client/gameclient.h>
#include <game/client/prediction/entities/character.h>
#include <game/collision.h>
#include <game/localization.h>

#include <algorithm>

CControls::CControls()
{
	mem_zero(&m_aLastData, sizeof(m_aLastData));
	std::fill(std::begin(m_aMouseOnAction), std::end(m_aMouseOnAction), false);
	std::fill(std::begin(m_aMousePos), std::end(m_aMousePos), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aMousePosOnAction), std::end(m_aMousePosOnAction), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aTargetPos), std::end(m_aTargetPos), vec2(0.0f, 0.0f));
	std::fill(std::begin(m_aMouseInputType), std::end(m_aMouseInputType), EMouseInputType::ABSOLUTE);
}

void CControls::OnReset()
{
	ResetInput(0);
	ResetInput(1);

	std::fill(std::begin(m_aAmmoCount), std::end(m_aAmmoCount), 0);

	m_LastSendTime = 0;
	m_MeowTarget = -1;
}

void CControls::ResetInput(int Dummy)
{
	if(m_GapDummy == Dummy)
		ReleaseGap();
	m_aAutoJump[Dummy] = {};
	if(m_MeowDummy == Dummy)
		m_MeowTarget = -1;
	m_aLastData[Dummy].m_Direction = 0;
	// simulate releasing the fire button
	if((m_aLastData[Dummy].m_Fire & 1) != 0)
		m_aLastData[Dummy].m_Fire++;
	m_aLastData[Dummy].m_Fire &= INPUT_STATE_MASK;
	m_aLastData[Dummy].m_Jump = 0;
	m_aInputData[Dummy] = m_aLastData[Dummy];

	m_aInputDirectionLeft[Dummy] = 0;
	m_aInputDirectionRight[Dummy] = 0;
}

void CControls::OnPlayerDeath()
{
	ReleaseGap();
	m_MeowTarget = -1;
	m_aAutoJump[g_Config.m_ClDummy] = {};
	std::fill(std::begin(m_aAmmoCount), std::end(m_aAmmoCount), 0);
}

void CControls::DisableMeowAssists()
{
	m_MeowTarget = -1;
	ReleaseGap();
	g_Config.m_MeowEsp = 0;
	g_Config.m_MeowMinimap = 0;
	g_Config.m_MeowAimbot = 0;
	g_Config.m_MeowHookAim = 0;
	g_Config.m_MeowAutoJump = 0;
}

void CControls::OnStateChange(int NewState, int OldState)
{
	if(OldState == IClient::STATE_ONLINE && NewState != IClient::STATE_ONLINE)
		DisableMeowAssists();
}

int CControls::MeowTarget() const
{
	if(m_MeowDummy != g_Config.m_ClDummy || m_MeowTarget < 0 ||
		!GameClient()->m_Snap.m_aCharacters[m_MeowTarget].m_Active)
		return -1;
	return m_MeowTarget;
}

bool CControls::GapHeld() const
{
	return m_GapDummy == g_Config.m_ClDummy;
}

void CControls::ReleaseGap()
{
	m_GapDummy = -1;
	m_GapWidth = 0;
	m_GapAligned = false;
}

void CControls::ApplyGap(CNetObj_PlayerInput &Input, int LocalId)
{
	const auto *pCharacter = GameClient()->m_PredictedWorld.GetCharacterById(LocalId);
	const auto *pSnap = GameClient()->m_Snap.m_pLocalCharacter;
	const vec2 Pos = pCharacter ? pCharacter->Core()->m_Pos : vec2(pSnap->m_X, pSnap->m_Y);
	const vec2 Velocity = pCharacter ? pCharacter->Core()->m_Vel : vec2(pSnap->m_VelX, pSnap->m_VelY) / 256.0f;
	const auto &Tuning = pCharacter ? pCharacter->Core()->m_Tuning : GameClient()->m_aTuning[g_Config.m_ClDummy];
	const int Width = Collision()->GetWidth();
	const Meow::CGap Gap = Meow::FindGap(Pos, vec2(Input.m_TargetX, Input.m_TargetY), Width, Collision()->GetHeight(), m_GapWidth ? m_GapCenter.x : -1.0f, [&](int X, int Y) {
		const int Index = Y * Width + X;
		return Meow::MapTile(Collision()->GetTileIndex(Index), Collision()->GetFrontTileIndex(Index), true, true) != Meow::EMapTile::AIR;
	});
	m_GapCenter = Gap.m_Center;
	m_GapWidth = Gap.m_Width;
	m_GapAligned = false;
	if(!m_GapWidth)
		return;

	const bool Grounded = Collision()->IsOnGround(Pos, CCharacterCore::PhysicalSize());
	const Meow::CGapMotion Motion{
		Grounded ? Tuning.m_GroundControlAccel : Tuning.m_AirControlAccel,
		Grounded ? Tuning.m_GroundControlSpeed : Tuning.m_AirControlSpeed,
		Grounded ? Tuning.m_GroundFriction : Tuning.m_AirFriction,
		VelocityRamp(length(Velocity) * SERVER_TICK_SPEED, Tuning.m_VelrampStart, Tuning.m_VelrampRange, Tuning.m_VelrampCurvature)};
	const float Offset = Gap.m_Center.x - Pos.x;
	Input.m_Direction = Motion.Direction(Offset, Velocity.x);
	m_GapAligned = std::abs(Offset) <= 1 && std::abs(Velocity.x) < 0.5f;
	Input.m_PlayerFlags &= ~PLAYERFLAG_INPUT_MANUAL;
}

std::optional<Meow::CAimSolution> CControls::FindMeowShot(int TargetId, vec2 Origin, bool Hook, int Weapon, float Range)
{
	const int Dummy = g_Config.m_ClDummy;
	const auto &Tuning = GameClient()->m_aTuning[Dummy];
	const auto &Player = GameClient()->m_aClients[TargetId];

	// Isolate the simulation from the live world. Tick(false) continues the
	// last known direction, including acceleration, gravity and wall contact.
	CCharacterCore Target{};
	Target.Init(nullptr, Collision());
	Target.Reset();
	Target.Read(&Player.m_RenderCur);
	CCharacter *pPredicted = GameClient()->m_PredictedWorld.GetCharacterById(TargetId);
	Target.m_Tuning = pPredicted ? pPredicted->Core()->m_Tuning : Tuning;
	auto Advance = [&] {
		Target.Tick(false);
		Target.Move();
		Target.Quantize();
		return Target.m_Pos - Origin;
	};
	// Only catch up to the local input tick if the client has not done so.
	if(!Player.m_IsPredicted)
	{
		const int Ticks = std::clamp(Client()->PredGameTick(Dummy) - Client()->GameTick(Dummy), 0, SERVER_TICK_SPEED / 4);
		for(int Tick = 0; Tick < Ticks; ++Tick)
			Advance();
	}
	const vec2 Current = Target.m_Pos - Origin;
	if(length(Current) > Range)
		return std::nullopt;

	int Tele = 0;
	if(Hook)
	{
		const auto Hit = Meow::HookIntercept(Current, Tuning.m_HookFireSpeed, Range, Advance);
		if(!Hit)
			return std::nullopt;
		const vec2 Aim = normalize(*Hit);
		const vec2 Start = Origin + Aim * Meow::HOOK_START;
		if(Collision()->IntersectLineTeleHook(Start, Origin + Aim * std::max(Meow::HOOK_START, length(*Hit)), nullptr, nullptr, &Tele))
			return std::nullopt;
		return Meow::CAimSolution{Aim, Origin + *Hit};
	}

	if(Collision()->IntersectLine(Origin, Player.m_RenderPos, nullptr, nullptr))
		return std::nullopt;
	if(const auto Path = Meow::ProjectilePath(Weapon, Tuning, GameClient()->m_GameInfo.m_PredictVanilla))
	{
		const auto Shot = Path->Intercept(Current, Advance);
		if(!Shot)
			return std::nullopt;
		const vec2 Impact = Path->Position(Origin, Shot->m_Direction, Shot->m_Time);
		if(distance(Impact, Origin) > Range || !Path->Trace(Origin, Shot->m_Direction, Shot->m_Time, [&](vec2 From, vec2 To, int) {
			   return Collision()->IntersectLineTeleWeapon(From, To, nullptr, nullptr, &Tele) == 0;
		   }))
			return std::nullopt;
		return Meow::CAimSolution{Shot->m_Direction, Impact};
	}

	const vec2 Aim = normalize(Current);
	if(Weapon == WEAPON_LASER || Weapon == WEAPON_SHOTGUN)
	{
		if(length(Current) > Tuning.m_LaserReach || Collision()->IntersectLineTeleWeapon(Origin, Target.m_Pos, nullptr, nullptr, &Tele))
			return std::nullopt;
	}
	else if((Weapon == WEAPON_HAMMER && !Meow::InHammerArea(Current, Aim)) || Collision()->IntersectLine(Origin, Target.m_Pos, nullptr, nullptr))
		return std::nullopt;
	return Meow::CAimSolution{Aim, Target.m_Pos};
}

void CControls::ApplyMeowAssists(CNetObj_PlayerInput &Input)
{
	const int PreviousId = MeowTarget();
	m_MeowTarget = -1;
	const int Dummy = g_Config.m_ClDummy;
	const auto &Snap = GameClient()->m_Snap;
	const int LocalId = Snap.m_LocalClientId;
	if((!GapHeld() && !g_Config.m_MeowAimbot && !g_Config.m_MeowHookAim && !g_Config.m_MeowAutoJump) ||
		Client()->State() != IClient::STATE_ONLINE || LocalId < 0 || !Snap.m_pLocalCharacter ||
		Snap.m_SpecInfo.m_Active || GameClient()->IsWorldPaused() || !(Input.m_PlayerFlags & PLAYERFLAG_PLAYING) ||
		GameClient()->m_GameConsole.IsActive() || GameClient()->m_MeowWheel.IsActive() ||
		GameClient()->m_Scoreboard.IsActive() || GameClient()->m_Emoticon.IsActive())
	{
		ReleaseGap();
		m_aAutoJump[Dummy] = {};
		return;
	}

	if(GapHeld())
		ApplyGap(Input, LocalId);
	else
		ReleaseGap();

	if(g_Config.m_MeowAutoJump)
	{
		CCharacter *pCharacter = GameClient()->m_PredictedWorld.GetCharacterById(LocalId);
		const bool Grounded = pCharacter ? pCharacter->IsGrounded() :
			Collision()->IsOnGround(GameClient()->m_LocalCharacterPos, CCharacterCore::PhysicalSize());
		Input.m_Jump = m_aAutoJump[Dummy].Update(Input.m_Jump != 0, Grounded);
	}
	else
		m_aAutoJump[Dummy] = {};

	const auto &Local = GameClient()->m_aClients[LocalId];
	const auto &Tuning = GameClient()->m_aTuning[Dummy];
	const bool Fire = g_Config.m_MeowAimbot && (Input.m_Fire & 1);
	// A hook already in flight cannot be steered. Let the weapon take over.
	const bool Hook = g_Config.m_MeowHookAim && Input.m_Hook && Tuning.m_PlayerHooking && !Local.m_HookHitDisabled &&
			  (!Fire || Local.m_RenderCur.m_HookState == HOOK_IDLE);
	const int Weapon = Local.m_RenderCur.m_Weapon;
	if(!Hook && (!Fire || (Weapon == WEAPON_HAMMER && Local.m_HammerHitDisabled) ||
			    (Weapon == WEAPON_GRENADE && Local.m_GrenadeHitDisabled) ||
			    (Weapon == WEAPON_SHOTGUN && Local.m_ShotgunHitDisabled) ||
			    (Weapon == WEAPON_LASER && Local.m_LaserHitDisabled)))
		return;

	const vec2 Origin(Local.m_RenderCur.m_X, Local.m_RenderCur.m_Y);
	const vec2 Center = GameClient()->m_Camera.m_Center;
	const CScreenRect View = Graphics()->MapScreenToWorld(Center.x, Center.y, 100, 100, 100, 0, 0, Graphics()->ScreenAspect(), GameClient()->m_Camera.m_Zoom);
	const float Range = Hook ? std::min<float>(g_Config.m_MeowAimRange, Tuning.m_HookLength) : g_Config.m_MeowAimRange;
	Meow::CAimSelection Selection(vec2(Input.m_TargetX, Input.m_TargetY), g_Config.m_MeowAimAngle, Range, PreviousId);
	for(int i = 0; i < MAX_CLIENTS; ++i)
	{
		const auto &Player = GameClient()->m_aClients[i];
		if(i == LocalId || !Snap.m_aCharacters[i].m_Active || !Player.m_Active || GameClient()->IsOtherTeam(i) || !View.Inside(Player.m_RenderPos))
			continue;
		if(Hook && Local.m_RenderCur.m_HookState == HOOK_GRABBED && Local.m_RenderCur.m_HookedPlayer != i)
			continue;
		Selection.ConsiderShot(i, Player.m_RenderPos - Origin, [&] {
			return FindMeowShot(i, Origin, Hook, Weapon, Range);
		});
	}
	if(Selection.m_Id < 0)
		return;

	m_MeowTarget = Selection.m_Id;
	m_MeowDummy = Dummy;
	m_MeowAimDirection = Selection.m_Direction;
	m_MeowImpact = Selection.m_Impact;
	// Keep angular precision even at close range when encoding integer input.
	Input.m_TargetX = round_to_int(Selection.m_Direction.x * 1000);
	Input.m_TargetY = round_to_int(Selection.m_Direction.y * 1000);
	// Report automated aiming using the same flags as other automated controls.
	Input.m_PlayerFlags &= ~PLAYERFLAG_INPUT_MANUAL;
	Input.m_PlayerFlags |= PLAYERFLAG_INPUT_ABSOLUTE;
}

struct CInputState
{
	CControls *m_pControls;
	int *m_apVariables[NUM_DUMMIES];
	bool m_IsMouseAction;
};

void CControls::ConKeyInputState(IConsole::IResult *pResult, void *pUserData)
{
	CInputState *pState = (CInputState *)pUserData;

	if(pState->m_pControls->GameClient()->m_GameInfo.m_BugDDRaceInput && pState->m_pControls->GameClient()->m_Snap.m_SpecInfo.m_Active)
		return;

	const int Stroke = pResult->GetInteger(0);
	*pState->m_apVariables[g_Config.m_ClDummy] = Stroke;

	if(Stroke != 0 && pState->m_IsMouseAction && g_Config.m_ClSubTickAiming && pState->m_pControls->GameClient()->m_Binds.m_HandlingNewBind)
		pState->m_pControls->m_aMouseOnAction[g_Config.m_ClDummy] = true;
}

void CControls::ConKeyInputCounter(IConsole::IResult *pResult, void *pUserData)
{
	CInputState *pState = (CInputState *)pUserData;

	if((pState->m_pControls->GameClient()->m_GameInfo.m_BugDDRaceInput && pState->m_pControls->GameClient()->m_Snap.m_SpecInfo.m_Active) || pState->m_pControls->GameClient()->m_Spectator.IsActive())
		return;

	int *pVariable = pState->m_apVariables[g_Config.m_ClDummy];
	const int Stroke = pResult->GetInteger(0);
	if(((*pVariable) & 1) != Stroke)
	{
		(*pVariable)++;
		if(Stroke != 0 && pState->m_IsMouseAction && g_Config.m_ClSubTickAiming && pState->m_pControls->GameClient()->m_Binds.m_HandlingNewBind)
			pState->m_pControls->m_aMouseOnAction[g_Config.m_ClDummy] = true;
	}
	*pVariable &= INPUT_STATE_MASK;
}

struct CInputSet
{
	CControls *m_pControls;
	int *m_apVariables[NUM_DUMMIES];
	int m_Value;
};

void CControls::ConKeyInputSet(IConsole::IResult *pResult, void *pUserData)
{
	CInputSet *pSet = (CInputSet *)pUserData;
	if(pResult->GetInteger(0))
	{
		*pSet->m_apVariables[g_Config.m_ClDummy] = pSet->m_Value;
	}
}

void CControls::ConKeyInputNextPrevWeapon(IConsole::IResult *pResult, void *pUserData)
{
	CInputSet *pSet = (CInputSet *)pUserData;
	ConKeyInputCounter(pResult, pSet);
	pSet->m_pControls->m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = 0;
}

void CControls::OnConsoleInit()
{
	Console()->Register("meow_assists_off", "", CFGFLAG_CLIENT, [](IConsole::IResult *, void *pUserData) {
		static_cast<CControls *>(pUserData)->DisableMeowAssists(); }, this, "Turn off all MeowClient assists");
	Console()->Register("+meow_gap", "", CFGFLAG_CLIENT, [](IConsole::IResult *pResult, void *pUserData) {
		auto *pControls = static_cast<CControls *>(pUserData);
		pControls->ReleaseGap();
		if(pResult->GetInteger(0) && pControls->Client()->State() == IClient::STATE_ONLINE)
			pControls->m_GapDummy = g_Config.m_ClDummy; }, this, "Hold to center horizontally on a nearby opening");
	// game commands
	{
		static CInputState s_State = {this, {&m_aInputDirectionLeft[0], &m_aInputDirectionLeft[1]}, false};
		Console()->Register("+left", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Move left");
	}
	{
		static CInputState s_State = {this, {&m_aInputDirectionRight[0], &m_aInputDirectionRight[1]}, false};
		Console()->Register("+right", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Move right");
	}
	{
		static CInputState s_State = {this, {&m_aInputData[0].m_Jump, &m_aInputData[1].m_Jump}, false};
		Console()->Register("+jump", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Jump");
	}
	{
		static CInputState s_State = {this, {&m_aInputData[0].m_Hook, &m_aInputData[1].m_Hook}, true};
		Console()->Register("+hook", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Hook");
	}
	{
		static CInputState s_State = {this, {&m_aInputData[0].m_Fire, &m_aInputData[1].m_Fire}, true};
		Console()->Register("+fire", "", CFGFLAG_CLIENT, ConKeyInputCounter, &s_State, "Fire");
	}
	{
		static CInputState s_State = {this, {&m_aShowHookColl[0], &m_aShowHookColl[1]}, false};
		Console()->Register("+showhookcoll", "", CFGFLAG_CLIENT, ConKeyInputState, &s_State, "Show Hook Collision");
	}

	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 1};
		Console()->Register("+weapon1", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to hammer");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 2};
		Console()->Register("+weapon2", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to gun");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 3};
		Console()->Register("+weapon3", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to shotgun");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 4};
		Console()->Register("+weapon4", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to grenade");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_WantedWeapon, &m_aInputData[1].m_WantedWeapon}, 5};
		Console()->Register("+weapon5", "", CFGFLAG_CLIENT, ConKeyInputSet, &s_Set, "Switch to laser");
	}

	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_NextWeapon, &m_aInputData[1].m_NextWeapon}, 0};
		Console()->Register("+nextweapon", "", CFGFLAG_CLIENT, ConKeyInputNextPrevWeapon, &s_Set, "Switch to next weapon");
	}
	{
		static CInputSet s_Set = {this, {&m_aInputData[0].m_PrevWeapon, &m_aInputData[1].m_PrevWeapon}, 0};
		Console()->Register("+prevweapon", "", CFGFLAG_CLIENT, ConKeyInputNextPrevWeapon, &s_Set, "Switch to previous weapon");
	}

	Console()->Register("tp_to_cursor", "", CFGFLAG_CLIENT, ConTpToCursor, this, "Practice: teleport yourself to your cursor");
	Console()->Register("tp_dummy_to_cursor", "", CFGFLAG_CLIENT, ConTpDummyToCursor, this, "Practice: teleport the other tee to your cursor");
}

void CControls::ConTpToCursor(IConsole::IResult *pResult, void *pUserData)
{
	CControls *pSelf = (CControls *)pUserData;
	if(pSelf->Client()->State() != IClient::STATE_ONLINE)
		return;

	pSelf->SendPracticeTeleportToCursor(g_Config.m_ClDummy ? IClient::CONN_DUMMY : IClient::CONN_MAIN);
}

void CControls::ConTpDummyToCursor(IConsole::IResult *pResult, void *pUserData)
{
	CControls *pSelf = (CControls *)pUserData;
	if(pSelf->Client()->State() != IClient::STATE_ONLINE)
		return;

	if(!pSelf->Client()->DummyConnected())
	{
		pSelf->GameClient()->Echo(Localize("Dummy is not connected"));
		return;
	}

	// Send on the inactive connection; the server only teleports the sender.
	pSelf->SendPracticeTeleportToCursor(g_Config.m_ClDummy ? IClient::CONN_MAIN : IClient::CONN_DUMMY);
}

vec2 CControls::CursorWorldPos() const
{
	const vec2 Center = GameClient()->m_Camera.m_Center;
	const vec2 TargetPos = m_aTargetPos[g_Config.m_ClDummy];
	return Center + (TargetPos - Center) * GameClient()->m_Camera.m_Zoom;
}

void CControls::SendPracticeTeleportToCursor(int Conn)
{
	const vec2 CursorPos = CursorWorldPos();
	CNetMsg_Cl_PracticeTeleport Msg;
	Msg.m_X = round_to_int(CursorPos.x);
	Msg.m_Y = round_to_int(CursorPos.y);
	Client()->SendPackMsg(Conn, &Msg, MSGFLAG_VITAL);
}

void CControls::OnMessage(int Msg, void *pRawMsg)
{
	if(Msg == NETMSGTYPE_SV_WEAPONPICKUP)
	{
		CNetMsg_Sv_WeaponPickup *pMsg = (CNetMsg_Sv_WeaponPickup *)pRawMsg;
		if(g_Config.m_ClAutoswitchWeapons)
			m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = pMsg->m_Weapon + 1;
		// We don't really know ammo count, until we'll switch to that weapon, but any non-zero count will suffice here
		m_aAmmoCount[std::max(0, pMsg->m_Weapon % NUM_WEAPONS)] = 10;
	}
}

int CControls::SnapInput(int *pData)
{
	// update player state
	if(GameClient()->m_Chat.IsActive())
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags = PLAYERFLAG_CHATTING;
	else if(GameClient()->m_Menus.IsActive())
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags = PLAYERFLAG_IN_MENU;
	else
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags = PLAYERFLAG_PLAYING;

	if(GameClient()->m_Scoreboard.IsActive())
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_SCOREBOARD;

	if(Client()->ServerCapAnyPlayerFlag() && GameClient()->m_Controls.m_aShowHookColl[g_Config.m_ClDummy])
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_AIM;

	if(Client()->ServerCapAnyPlayerFlag() && GameClient()->m_Camera.CamType() == CCamera::CAMTYPE_SPEC)
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_SPEC_CAM;

	switch(m_aMouseInputType[g_Config.m_ClDummy])
	{
	case CControls::EMouseInputType::AUTOMATED:
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_INPUT_ABSOLUTE;
		break;
	case CControls::EMouseInputType::ABSOLUTE:
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_INPUT_ABSOLUTE | PLAYERFLAG_INPUT_MANUAL;
		break;
	case CControls::EMouseInputType::RELATIVE:
		m_aInputData[g_Config.m_ClDummy].m_PlayerFlags |= PLAYERFLAG_INPUT_MANUAL;
		break;
	}

	const int PreviousFlags = m_aLastData[g_Config.m_ClDummy].m_PlayerFlags;
	bool Send = false;

	// we freeze the input if chat or menu is activated
	if(!(m_aInputData[g_Config.m_ClDummy].m_PlayerFlags & PLAYERFLAG_PLAYING))
	{
		if(!GameClient()->m_GameInfo.m_BugDDRaceInput)
		{
			m_aLastData[g_Config.m_ClDummy].m_PlayerFlags = m_aInputData[g_Config.m_ClDummy].m_PlayerFlags;
			ResetInput(g_Config.m_ClDummy);
		}

		// set the target anyway though so that we can keep seeing our surroundings,
		// even if chat or menu are activated
		m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)m_aMousePos[g_Config.m_ClDummy].x;
		m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)m_aMousePos[g_Config.m_ClDummy].y;

		// send once a second just to be sure
		Send = Send || time_get() > m_LastSendTime + time_freq();
	}
	else
	{
		m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)m_aMousePos[g_Config.m_ClDummy].x;
		m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)m_aMousePos[g_Config.m_ClDummy].y;

		if(g_Config.m_ClSubTickAiming && m_aMousePosOnAction[g_Config.m_ClDummy] != vec2(0.0f, 0.0f))
		{
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)m_aMousePosOnAction[g_Config.m_ClDummy].x;
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)m_aMousePosOnAction[g_Config.m_ClDummy].y;
			m_aMousePosOnAction[g_Config.m_ClDummy] = vec2(0.0f, 0.0f);
		}

		if(!m_aInputData[g_Config.m_ClDummy].m_TargetX && !m_aInputData[g_Config.m_ClDummy].m_TargetY)
		{
			m_aInputData[g_Config.m_ClDummy].m_TargetX = 1;
			m_aMousePos[g_Config.m_ClDummy].x = 1;
		}

		// set direction
		m_aInputData[g_Config.m_ClDummy].m_Direction = 0;
		if(m_aInputDirectionLeft[g_Config.m_ClDummy] && !m_aInputDirectionRight[g_Config.m_ClDummy])
			m_aInputData[g_Config.m_ClDummy].m_Direction = -1;
		if(!m_aInputDirectionLeft[g_Config.m_ClDummy] && m_aInputDirectionRight[g_Config.m_ClDummy])
			m_aInputData[g_Config.m_ClDummy].m_Direction = 1;

		// dummy copy moves
		if(g_Config.m_ClDummyCopyMoves)
		{
			CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;

			// Don't copy any input to dummy when spectating others
			if(!GameClient()->m_Snap.m_SpecInfo.m_Active || GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
			{
				pDummyInput->m_Direction = m_aInputData[g_Config.m_ClDummy].m_Direction;
				pDummyInput->m_Hook = m_aInputData[g_Config.m_ClDummy].m_Hook;
				pDummyInput->m_Jump = m_aInputData[g_Config.m_ClDummy].m_Jump;
				pDummyInput->m_PlayerFlags = m_aInputData[g_Config.m_ClDummy].m_PlayerFlags;
				pDummyInput->m_TargetX = m_aInputData[g_Config.m_ClDummy].m_TargetX;
				pDummyInput->m_TargetY = m_aInputData[g_Config.m_ClDummy].m_TargetY;
				pDummyInput->m_WantedWeapon = m_aInputData[g_Config.m_ClDummy].m_WantedWeapon;

				if(!g_Config.m_ClDummyControl)
					pDummyInput->m_Fire += m_aInputData[g_Config.m_ClDummy].m_Fire - m_aLastData[g_Config.m_ClDummy].m_Fire;

				pDummyInput->m_NextWeapon += m_aInputData[g_Config.m_ClDummy].m_NextWeapon - m_aLastData[g_Config.m_ClDummy].m_NextWeapon;
				pDummyInput->m_PrevWeapon += m_aInputData[g_Config.m_ClDummy].m_PrevWeapon - m_aLastData[g_Config.m_ClDummy].m_PrevWeapon;
			}

			m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
		}

		if(g_Config.m_ClDummyControl)
		{
			CNetObj_PlayerInput *pDummyInput = &GameClient()->m_DummyInput;
			pDummyInput->m_Jump = g_Config.m_ClDummyJump;

			if(g_Config.m_ClDummyFire)
				pDummyInput->m_Fire = g_Config.m_ClDummyFire;
			else if((pDummyInput->m_Fire & 1) != 0)
				pDummyInput->m_Fire++;

			pDummyInput->m_Hook = g_Config.m_ClDummyHook;
			m_aInputData[!g_Config.m_ClDummy] = *pDummyInput;
		}

		// stress testing
		if(g_Config.m_DbgStress)
		{
			float t = Client()->LocalTime();
			mem_zero(&m_aInputData[g_Config.m_ClDummy], sizeof(m_aInputData[0]));

			m_aInputData[g_Config.m_ClDummy].m_Direction = ((int)t / 2) & 1;
			m_aInputData[g_Config.m_ClDummy].m_Jump = ((int)t);
			m_aInputData[g_Config.m_ClDummy].m_Fire = ((int)(t * 10));
			m_aInputData[g_Config.m_ClDummy].m_Hook = ((int)(t * 2)) & 1;
			m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = ((int)t) % NUM_WEAPONS;
			m_aInputData[g_Config.m_ClDummy].m_TargetX = (int)(std::sin(t * 3) * 100.0f);
			m_aInputData[g_Config.m_ClDummy].m_TargetY = (int)(std::cos(t * 3) * 100.0f);
		}

		// check if we need to send input
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_Fire != m_aLastData[g_Config.m_ClDummy].m_Fire;
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_Hook != m_aLastData[g_Config.m_ClDummy].m_Hook;
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_WantedWeapon != m_aLastData[g_Config.m_ClDummy].m_WantedWeapon;
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_NextWeapon != m_aLastData[g_Config.m_ClDummy].m_NextWeapon;
		Send = Send || m_aInputData[g_Config.m_ClDummy].m_PrevWeapon != m_aLastData[g_Config.m_ClDummy].m_PrevWeapon;
		Send = Send || time_get() > m_LastSendTime + time_freq() / 25; // send at least 25 Hz
		Send = Send || (GameClient()->m_Snap.m_pLocalCharacter && GameClient()->m_Snap.m_pLocalCharacter->m_Weapon == WEAPON_NINJA && (m_aInputData[g_Config.m_ClDummy].m_Direction || m_aInputData[g_Config.m_ClDummy].m_Jump || m_aInputData[g_Config.m_ClDummy].m_Hook));
	}

	// Keep the physical cursor, held keys and dummy controls independent of assists.
	CNetObj_PlayerInput Output = m_aInputData[g_Config.m_ClDummy];
	ApplyMeowAssists(Output);
	const auto &Last = m_aLastData[g_Config.m_ClDummy];
	Send = Send || (m_MeowTarget >= 0 && (Output.m_TargetX != Last.m_TargetX || Output.m_TargetY != Last.m_TargetY));
	Send = Send || Output.m_Direction != Last.m_Direction || Output.m_Jump != Last.m_Jump || Output.m_PlayerFlags != PreviousFlags;
	m_aLastData[g_Config.m_ClDummy] = Output;

	if(!Send)
		return 0;

	m_LastSendTime = time_get();
	mem_copy(pData, &Output, sizeof(Output));
	return sizeof(Output);
}

void CControls::OnRender()
{
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;

	if(g_Config.m_ClAutoswitchWeaponsOutOfAmmo && !GameClient()->m_GameInfo.m_UnlimitedAmmo && GameClient()->m_Snap.m_pLocalCharacter)
	{
		// Keep track of ammo count, we know weapon ammo only when we switch to that weapon, this is tracked on server and protocol does not track that
		m_aAmmoCount[std::max(0, GameClient()->m_Snap.m_pLocalCharacter->m_Weapon % NUM_WEAPONS)] = GameClient()->m_Snap.m_pLocalCharacter->m_AmmoCount;
		// Autoswitch weapon if we're out of ammo
		if(m_aInputData[g_Config.m_ClDummy].m_Fire % 2 != 0 &&
			GameClient()->m_Snap.m_pLocalCharacter->m_AmmoCount == 0 &&
			GameClient()->m_Snap.m_pLocalCharacter->m_Weapon != WEAPON_HAMMER &&
			GameClient()->m_Snap.m_pLocalCharacter->m_Weapon != WEAPON_NINJA)
		{
			int Weapon;
			for(Weapon = WEAPON_LASER; Weapon > WEAPON_GUN; Weapon--)
			{
				if(Weapon == GameClient()->m_Snap.m_pLocalCharacter->m_Weapon)
					continue;
				if(m_aAmmoCount[Weapon] > 0)
					break;
			}
			if(Weapon != GameClient()->m_Snap.m_pLocalCharacter->m_Weapon)
				m_aInputData[g_Config.m_ClDummy].m_WantedWeapon = Weapon + 1;
		}
	}

	// update target pos
	if(GameClient()->m_Snap.m_pGameInfoObj && !GameClient()->m_Snap.m_SpecInfo.m_Active)
	{
		// make sure to compensate for smooth dyncam to ensure the cursor stays still in world space if zoomed
		vec2 DyncamOffsetDelta = GameClient()->m_Camera.m_DyncamTargetCameraOffset - GameClient()->m_Camera.m_aDyncamCurrentCameraOffset[g_Config.m_ClDummy];
		float Zoom = GameClient()->m_Camera.m_Zoom;
		m_aTargetPos[g_Config.m_ClDummy] = GameClient()->m_LocalCharacterPos + m_aMousePos[g_Config.m_ClDummy] - DyncamOffsetDelta + DyncamOffsetDelta / Zoom;
	}
	else if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_UsePosition)
	{
		m_aTargetPos[g_Config.m_ClDummy] = GameClient()->m_Snap.m_SpecInfo.m_Position + m_aMousePos[g_Config.m_ClDummy];
	}
	else
	{
		m_aTargetPos[g_Config.m_ClDummy] = m_aMousePos[g_Config.m_ClDummy];
	}
}

bool CControls::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	if(GameClient()->IsWorldPaused())
		return false;

	if(CursorType == IInput::CURSOR_JOYSTICK && g_Config.m_InpControllerAbsolute && GameClient()->m_Snap.m_pGameInfoObj && !GameClient()->m_Snap.m_SpecInfo.m_Active)
	{
		vec2 AbsoluteDirection;
		if(Input()->GetActiveJoystick()->Absolute(&AbsoluteDirection.x, &AbsoluteDirection.y))
		{
			m_aMousePos[g_Config.m_ClDummy] = AbsoluteDirection * GetMaxMouseDistance();
			GameClient()->m_Controls.m_aMouseInputType[g_Config.m_ClDummy] = CControls::EMouseInputType::ABSOLUTE;
		}
		return true;
	}

	float Factor = 1.0f;
	if(g_Config.m_ClDyncam && g_Config.m_ClDyncamMousesens)
	{
		Factor = g_Config.m_ClDyncamMousesens / 100.0f;
	}
	else
	{
		switch(CursorType)
		{
		case IInput::CURSOR_MOUSE:
			Factor = g_Config.m_InpMousesens / 100.0f;
			break;
		case IInput::CURSOR_JOYSTICK:
			Factor = g_Config.m_InpControllerSens / 100.0f;
			break;
		default:
			dbg_assert_failed("CControls::OnCursorMove CursorType %d", (int)CursorType);
		}
	}

	if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
		Factor *= GameClient()->m_Camera.m_Zoom;

	m_aMousePos[g_Config.m_ClDummy] += vec2(x, y) * Factor;
	GameClient()->m_Controls.m_aMouseInputType[g_Config.m_ClDummy] = CControls::EMouseInputType::RELATIVE;
	ClampMousePos();
	return true;
}

void CControls::ClampMousePos()
{
	if(GameClient()->m_Snap.m_SpecInfo.m_Active && GameClient()->m_Snap.m_SpecInfo.m_SpectatorId < 0)
	{
		m_aMousePos[g_Config.m_ClDummy].x = std::clamp(m_aMousePos[g_Config.m_ClDummy].x, -201.0f * 32, (Collision()->GetWidth() + 201.0f) * 32.0f);
		m_aMousePos[g_Config.m_ClDummy].y = std::clamp(m_aMousePos[g_Config.m_ClDummy].y, -201.0f * 32, (Collision()->GetHeight() + 201.0f) * 32.0f);
	}
	else
	{
		const float MouseMin = GetMinMouseDistance();
		const float MouseMax = GetMaxMouseDistance();

		float MouseDistance = length(m_aMousePos[g_Config.m_ClDummy]);
		if(MouseDistance < 0.001f)
		{
			m_aMousePos[g_Config.m_ClDummy].x = 0.001f;
			m_aMousePos[g_Config.m_ClDummy].y = 0;
			MouseDistance = 0.001f;
		}
		if(MouseDistance < MouseMin)
			m_aMousePos[g_Config.m_ClDummy] = normalize_pre_length(m_aMousePos[g_Config.m_ClDummy], MouseDistance) * MouseMin;
		MouseDistance = length(m_aMousePos[g_Config.m_ClDummy]);
		if(MouseDistance > MouseMax)
			m_aMousePos[g_Config.m_ClDummy] = normalize_pre_length(m_aMousePos[g_Config.m_ClDummy], MouseDistance) * MouseMax;
	}
}

float CControls::GetMinMouseDistance() const
{
	return g_Config.m_ClDyncam ? g_Config.m_ClDyncamMinDistance : g_Config.m_ClMouseMinDistance;
}

float CControls::GetMaxMouseDistance() const
{
	float CameraMaxDistance = 200.0f;
	float FollowFactor = (g_Config.m_ClDyncam ? g_Config.m_ClDyncamFollowFactor : g_Config.m_ClMouseFollowfactor) / 100.0f;
	float DeadZone = g_Config.m_ClDyncam ? g_Config.m_ClDyncamDeadzone : g_Config.m_ClMouseDeadzone;
	float MaxDistance = g_Config.m_ClDyncam ? g_Config.m_ClDyncamMaxDistance : g_Config.m_ClMouseMaxDistance;
	return std::min(FollowFactor != 0.0f ? CameraMaxDistance / FollowFactor + DeadZone : MaxDistance, MaxDistance);
}
