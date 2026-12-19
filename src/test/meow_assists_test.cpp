#include <game/client/components/meow_assists.h>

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
