#include <game/client/components/meow_esp.h>

#include <gtest/gtest.h>

TEST(MeowEsp, DirectionalHammerReach)
{
	const vec2 Right(1, 0);
	EXPECT_TRUE(Meow::InHammerArea(vec2(62.9f, 0), Right));
	EXPECT_FALSE(Meow::InHammerArea(vec2(63, 0), Right));
	EXPECT_FALSE(Meow::InHammerArea(vec2(-22, 0), Right));
	EXPECT_TRUE(Meow::InHammerArea(vec2(21, 41), Right));
	EXPECT_FALSE(Meow::InHammerArea(vec2(21, 42), Right));
}

TEST(MeowEsp, EdgeIndicatorsPreserveBearing)
{
	const vec2 HalfView(400, 300);
	EXPECT_EQ(Meow::EdgePosition(vec2(1200, 60), HalfView), vec2(400, 20));
	EXPECT_EQ(Meow::EdgePosition(vec2(24, -1200), HalfView), vec2(6, -300));
	EXPECT_EQ(Meow::EdgePosition(vec2(50, 20), HalfView), vec2(50, 20));
}

TEST(MeowEsp, RadarClampsToRim)
{
	EXPECT_EQ(Meow::RadarPosition(vec2(0, 0), 0, 40), vec2(0, 0));
	EXPECT_EQ(Meow::RadarPosition(vec2(0, 500), 1000, 40), vec2(0, 20));
	EXPECT_NEAR(length(Meow::RadarPosition(vec2(-3000, 4000), 1000, 40)), 40, 0.001f);
}
