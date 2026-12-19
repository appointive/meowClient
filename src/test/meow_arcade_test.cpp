#include <game/client/components/meow_arcade.h>

#include <gtest/gtest.h>

namespace
{
	void Catch(CStarfall &Game, CStarfall::EKind Kind)
	{
		Game.m_aDrops[0] = {Game.m_X, CStarfall::PLAYER_Y - 1, 100, Kind};
		Game.Tick(0.01f, Game.m_X);
	}
}

TEST(Starfall, ComboAndMiss)
{
	CStarfall Game;
	Game.Start(12);
	for(int i = 0; i < 4; ++i)
		Catch(Game, CStarfall::EKind::STAR);
	EXPECT_EQ(Game.m_Score, 50);
	EXPECT_EQ(Game.Multiplier(), 2);
	for(int i = 0; i < 20; ++i)
		Catch(Game, CStarfall::EKind::STAR);
	EXPECT_EQ(Game.Multiplier(), 5);
	Game.m_aDrops[0] = {0, CStarfall::HEIGHT + 12, 100, CStarfall::EKind::STAR};
	Game.Tick(0.01f, Game.m_X);
	EXPECT_EQ(Game.Multiplier(), 1);
	EXPECT_EQ(Game.m_Lives, 3);
}

TEST(Starfall, ShieldAndExpiry)
{
	CStarfall Game;
	Game.Start(1);
	Catch(Game, CStarfall::EKind::SHIELD);
	Catch(Game, CStarfall::EKind::MINE);
	EXPECT_EQ(Game.m_Lives, 3);
	EXPECT_EQ(Game.m_Score, 25);
	Game.m_Shield = 0.008f;
	Catch(Game, CStarfall::EKind::MINE);
	EXPECT_EQ(Game.m_Lives, 2);
	EXPECT_EQ(Game.m_Shield, 0);
}

TEST(Starfall, GameOverAndRestart)
{
	CStarfall Game;
	Game.Start(7);
	for(int i = 0; i < 4; ++i)
		Catch(Game, CStarfall::EKind::MINE);
	EXPECT_TRUE(Game.Finished());
	EXPECT_EQ(Game.m_Lives, 0);
	Catch(Game, CStarfall::EKind::STAR);
	EXPECT_EQ(Game.m_Score, 0);
	Game.Start(4);
	EXPECT_FALSE(Game.Finished());
	EXPECT_EQ(Game.m_Lives, 3);
	EXPECT_EQ(Game.m_Time, 0);
	for(const auto &Drop : Game.m_aDrops)
		EXPECT_EQ(Drop.m_Speed, 0);
}

TEST(Starfall, ClockAndMovement)
{
	CStarfall Game;
	Game.Tick(0.02f, 0);
	EXPECT_EQ(Game.m_Time, 0);
	Game.Start(5);
	Game.Tick(10.0f, 0);
	EXPECT_EQ(Game.m_Time, 0.05f);
	EXPECT_GE(Game.m_X, CStarfall::WIDTH / 2 - 39);
	for(int i = 0; i < 60; ++i)
		Game.Tick(0.02f, -300);
	EXPECT_EQ(Game.m_X, 20);
	Game.m_Time = CStarfall::DURATION - 0.001f;
	Game.Tick(0.02f, Game.m_X);
	EXPECT_TRUE(Game.Finished());
	EXPECT_EQ(Game.m_Time, CStarfall::DURATION);
}

TEST(Starfall, FullRound)
{
	CStarfall Game;
	Game.Start(42);
	for(int Frame = 0; Frame < 2600 && !Game.Finished(); ++Frame)
	{
		Game.m_Shield = 5;
		Game.Tick(1.0f / 60, Game.m_X);
	}
	EXPECT_TRUE(Game.Finished());
	EXPECT_EQ(Game.m_Lives, 3);
	EXPECT_GT(Game.m_Score, 0);
}
