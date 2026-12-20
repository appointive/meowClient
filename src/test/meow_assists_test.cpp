#include <game/client/components/meow_aim.h>
#include <game/client/components/meow_assists.h>
#include <game/client/components/meow_gap.h>

#include <gtest/gtest.h>

TEST(MeowAssists, SelectClosestAngleThenDistance)
{
	Meow::CAimSelection Target(vec2(1, 0), 30, 600);
	auto Clear = [] { return true; };
	Target.Consider(2, vec2(90, 30), Clear);
	Target.Consider(3, vec2(500, 0), Clear);
	EXPECT_EQ(Target.m_Id, 3);
	Target.Consider(1, vec2(80, 0), Clear);
	EXPECT_EQ(Target.m_Id, 1);
	EXPECT_EQ(Target.m_Direction, vec2(1, 0));
	EXPECT_EQ(Target.m_Impact, vec2(80, 0));
	Target.Consider(4, vec2(120, 45), [] {
		ADD_FAILURE() << "Lower priority candidate should skip simulation";
		return true;
	});
}

TEST(MeowAssists, ExcludeBlockedAndOutOfBounds)
{
	Meow::CAimSelection Target(vec2(1, 0), 25, 300);
	auto Clear = [] { return true; };
	Target.Consider(0, vec2(100, 0), [] { return false; });
	Target.Consider(1, vec2(301, 0), Clear);
	Target.Consider(2, vec2(10, -50), Clear);
	Target.Consider(3, vec2(-5, 0), Clear);
	Target.Consider(4, vec2(0, 0), Clear);
	EXPECT_EQ(Target.m_Id, -1);
	Target.Consider(5, vec2(300, 0), Clear);
	EXPECT_EQ(Target.m_Id, 5);
}

TEST(MeowAssists, StableLockWithinConeOnly)
{
	auto Clear = [] { return true; };
	Meow::CAimSelection Target(vec2(1, 0), 25, 600, 2);
	Target.Consider(2, vec2(200, 5), Clear);
	Target.Consider(1, vec2(100, 0), Clear);
	EXPECT_EQ(Target.m_Id, 2);

	Meow::CAimSelection Changed(vec2(1, 0), 25, 600, 2);
	Changed.Consider(2, vec2(200, 20), Clear);
	Changed.Consider(1, vec2(100, 0), Clear);
	EXPECT_EQ(Changed.m_Id, 1);

	Meow::CAimSelection Lost(vec2(1, 0), 25, 600, 2);
	Lost.ConsiderShot(2, vec2(200, 0), [] {
		return std::optional{Meow::CAimSolution{vec2(0, -1), vec2(200, -50)}};
	});
	Lost.Consider(2, vec2(200, 0), [] { return false; });
	Lost.Consider(2, vec2(100, 50), Clear);
	EXPECT_EQ(Lost.m_Id, -1);
}

TEST(MeowAssists, InterceptMovingTeeWithDrop)
{
	CTuningParams Tune;
	for(int Weapon : {WEAPON_GUN, WEAPON_GRENADE, WEAPON_SHOTGUN})
	{
		auto Path = Meow::ProjectilePath(Weapon, Tune, true);
		ASSERT_TRUE(Path);
		const vec2 Delta(320, -10);
		const vec2 Velocity(120, -80);
		int Ticks = 0;
		const auto Shot = Path->Intercept(Delta, [&] {
			return Delta + Velocity * (++Ticks / (float)SERVER_TICK_SPEED);
		});
		ASSERT_TRUE(Shot);
		const vec2 Hit = CalcPos(Shot->m_Direction * Meow::HAMMER_OFFSET, Shot->m_Direction, Path->m_Curvature, Path->m_Speed, Shot->m_Time);
		EXPECT_LT(distance(Hit, Delta + Velocity * Shot->m_Time), 0.1f);
		EXPECT_LT(Shot->m_Direction.y, normalize(Delta).y);
	}
	EXPECT_FALSE(Meow::ProjectilePath(WEAPON_SHOTGUN, Tune, false));
	EXPECT_FALSE(Meow::ProjectilePath(WEAPON_LASER, Tune, true));
}

TEST(MeowAssists, RejectImpossibleShotsAndStopAtImpact)
{
	Meow::CProjectilePath Path{1000, 0, 0.5f};
	const vec2 Delta(310, 0);
	EXPECT_FALSE(Path.Intercept(vec2(550, 0), [] { return vec2(550, 0); }));
	vec2 Running = Delta;
	EXPECT_FALSE(Path.Intercept(Delta, [&] { return Running += vec2(25, 0); }));
	const auto Shot = Path.Intercept(Delta, [&] { return Delta; });
	ASSERT_TRUE(Shot);
	EXPECT_NEAR(Shot->m_Time, 0.289f, 0.0001f);
	EXPECT_TRUE(Path.Trace(vec2(0, 0), Shot->m_Direction, Shot->m_Time, [](vec2, vec2 To, int) { return To.x < 311; }));
	EXPECT_FALSE(Path.Trace(vec2(0, 0), Shot->m_Direction, Shot->m_Time, [](vec2, vec2 To, int) { return To.x < 305; }));
	Path.m_Speed = 0;
	EXPECT_FALSE(Path.Intercept(Delta, [&] { return Delta; }));
}

TEST(MeowAssists, HookTravelsOnLaunchTick)
{
	vec2 Pos(100, 0);
	auto Move = [&] { return Pos += vec2(0, 8); };
	EXPECT_EQ(Meow::HookIntercept(Pos, 80, 380, Move), vec2(100, 0));
	Pos = vec2(270, 0);
	EXPECT_EQ(Meow::HookIntercept(Pos, 80, 380, Move), vec2(270, 16));
	Pos = vec2(380, 0);
	EXPECT_FALSE(Meow::HookIntercept(Pos, 80, 380, Move));
	EXPECT_FALSE(Meow::HookIntercept(Pos, 0, 380, Move));
}

TEST(MeowAssists, StickyHookKeepsOneTeeAcrossServerRelease)
{
	using EAction = Meow::CStickyHook::EAction;
	Meow::CStickyHook Hook;
	EXPECT_EQ(Hook.Update(0, true, HOOK_IDLE, -1, false), EAction::ACQUIRE);
	Hook.Lock(7);
	EXPECT_EQ(Hook.Update(0, true, HOOK_FLYING, -1, true), EAction::TRACK);
	for(int i = 0; i < 80; ++i)
		EXPECT_EQ(Hook.Update(0, true, HOOK_GRABBED, 7, true), EAction::TRACK);
	EXPECT_EQ(Hook.Update(0, true, HOOK_RETRACTED, -1, true), EAction::RELEASE);
	EXPECT_EQ(Hook.Update(0, true, HOOK_RETRACTED, -1, true), EAction::RELEASE);
	EXPECT_EQ(Hook.Update(0, true, HOOK_IDLE, -1, true), EAction::RETRY);
	EXPECT_EQ(Hook.Update(0, true, HOOK_IDLE, -1, true), EAction::RETRY);
	EXPECT_EQ(Hook.Target(), 7);
	EXPECT_EQ(Hook.Update(0, true, HOOK_GRABBED, 7, true), EAction::TRACK);
	EXPECT_EQ(Hook.Update(0, false, HOOK_GRABBED, 7, true), EAction::MANUAL);
	EXPECT_EQ(Hook.Target(), -1);
}

TEST(MeowAssists, StickyHookRespectsManualAndGroundHooks)
{
	using EAction = Meow::CStickyHook::EAction;
	Meow::CStickyHook Hook;
	EXPECT_EQ(Hook.Update(0, true, HOOK_IDLE, -1, false), EAction::ACQUIRE);
	// A manual launch with no initial target must never automatically retry.
	EXPECT_EQ(Hook.Update(0, true, HOOK_RETRACTED, -1, false), EAction::MANUAL);
	for(int Attached : {-1, 3})
	{
		Hook.Update(0, false, HOOK_IDLE, -1, false);
		Hook.Update(0, true, HOOK_IDLE, -1, false);
		Hook.Lock(7);
		EXPECT_EQ(Hook.Update(0, true, HOOK_GRABBED, Attached, true), EAction::MANUAL);
		EXPECT_EQ(Hook.Target(), -1);
		EXPECT_EQ(Hook.Update(0, true, HOOK_RETRACTED, -1, true), EAction::MANUAL);
	}
}

TEST(MeowAssists, StickyHookInvalidationAndDummySwap)
{
	using EAction = Meow::CStickyHook::EAction;
	Meow::CStickyHook Hook;
	Hook.Update(0, true, HOOK_IDLE, -1, false);
	Hook.Lock(3);
	EXPECT_EQ(Hook.Update(0, true, HOOK_RETRACT_START, -1, true), EAction::RELEASE);
	EXPECT_EQ(Hook.Update(0, true, HOOK_IDLE, -1, false), EAction::RELEASE);
	EXPECT_EQ(Hook.Target(), -1);
	// A new player occupying the old slot cannot inherit the lock.
	EXPECT_EQ(Hook.Update(0, true, HOOK_IDLE, -1, true), EAction::RELEASE);
	Hook.Update(0, false, HOOK_IDLE, -1, false);
	EXPECT_EQ(Hook.Update(0, true, HOOK_IDLE, -1, true), EAction::ACQUIRE);
	Hook.Lock(5);
	EXPECT_EQ(Hook.Update(1, true, HOOK_FLYING, -1, true), EAction::MANUAL);
	EXPECT_EQ(Hook.Target(), -1);
}

TEST(MeowAssists, HookTouchesWithTipAndAvoidsInterveningTee)
{
	const vec2 Near(144, 0);
	EXPECT_EQ(Meow::HookIntercept(Near, 80, 380, [] { return vec2(160, 30); }), Near);
	const vec2 Target(265, 0);
	const vec2 Blocker(155, 24);
	auto Aim = Meow::HookDirection(Target, 80, 380, 2, [&](vec2 D, float) {
		return !Meow::HookIntercepted(D * 122, D * 202, Blocker, Target, false);
	});
	ASSERT_TRUE(Aim);
	EXPECT_LT(Aim->y, 0);
	EXPECT_LT(distance(Target, *Aim * dot(Target, *Aim)), Meow::HOOK_RADIUS);
	EXPECT_FALSE(Meow::HookDirection(Target, 80, 380, 2, [](vec2, float) { return false; }));
	EXPECT_TRUE(Meow::HookIntercepted(vec2(202, 0), vec2(282, 0), vec2(247, 0), Target, true));
	EXPECT_FALSE(Meow::HookIntercepted(vec2(202, 0), vec2(282, 0), vec2(276, 0), Target, true));
}

TEST(MeowAssists, HoldToJumpOnLanding)
{
	Meow::CAutoJump Jump;
	EXPECT_TRUE(Jump.Update(true, true));
	EXPECT_FALSE(Jump.Update(true, true));
	EXPECT_FALSE(Jump.Update(true, false));
	EXPECT_FALSE(Jump.Update(true, false));
	EXPECT_TRUE(Jump.Update(true, true));
	EXPECT_FALSE(Jump.Update(false, false));
	EXPECT_TRUE(Jump.Update(true, false)); // An intentional air jump.
	EXPECT_FALSE(Jump.Update(false, true));
}

TEST(MeowGap, FindsAndKeepsAimedOpening)
{
	const vec2 Pos(8 * 32 + 16, 5 * 32 + 16);
	auto Blocked = [](int X, int Y) {
		return Y >= 7 && Y <= 10 && X != 6 && X != 10;
	};
	const auto Right = Meow::FindGap(Pos, vec2(1, 1), 16, 16, -1, Blocked);
	EXPECT_EQ(Right.m_Width, 1);
	EXPECT_EQ(Right.m_Center, vec2(336, 240));
	const auto Left = Meow::FindGap(Pos, vec2(-1, 1), 16, 16, -1, Blocked);
	EXPECT_EQ(Left.m_Center, vec2(208, 240));
	const auto Locked = Meow::FindGap(Pos, vec2(-1, 1), 16, 16, Right.m_Center.x, Blocked);
	EXPECT_EQ(Locked.m_Center, Right.m_Center);
}

TEST(MeowGap, RejectsInaccessibleGapsAndMapEdges)
{
	const vec2 Pos(80, 80);
	auto Blocked = [](int X, int Y) {
		EXPECT_GE(X, 0);
		EXPECT_LT(X, 10);
		EXPECT_GE(Y, 0);
		EXPECT_LT(Y, 10);
		return X == 3 || (X == 5 && Y > 3);
	};
	EXPECT_EQ(Meow::FindGap(Pos, vec2(1, 1), 10, 10, -1, Blocked).m_Width, 0);
	EXPECT_EQ(Meow::FindGap(vec2(-10, 0), vec2(0, 1), 10, 10, -1, Blocked).m_Width, 0);
	EXPECT_EQ(Meow::FindGap(Pos, vec2(0, 1), 10, 10, -1, [](int, int) { return false; }).m_Width, 0);
}

TEST(MeowGap, CentersInBothDirectionsAndBrakes)
{
	for(const Meow::CGapMotion Motion : {Meow::CGapMotion{2, 10, 0.5f, 1}, Meow::CGapMotion{1.5f, 5, 0.95f, 1}})
	{
		EXPECT_EQ(Motion.Direction(0, 0), 0);
		// At speed 8, ground friction brakes faster than pressing left.
		const int Brake = Motion.Direction(1, 8);
		EXPECT_EQ(Brake, Motion.m_Friction == 0.5f ? 0 : -1);
		EXPECT_LT(Motion.NextSpeed(8, Brake), 8);
		for(int Side : {-1, 1})
		{
			float Offset = Side * 91.0f;
			float Velocity = -Side * 4.0f;
			for(int Tick = 0; Tick < 50; ++Tick)
			{
				const int Input = Motion.Direction(Offset, Velocity);
				Velocity = Motion.NextSpeed(Velocity, Input);
				Offset -= std::round(Velocity);
			}
			EXPECT_LE(std::abs(Offset), 1.0f);
			EXPECT_LT(std::abs(Velocity), 0.5f);
		}
	}
}
