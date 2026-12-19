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
