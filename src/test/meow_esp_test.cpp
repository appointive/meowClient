#include <game/client/components/meow_esp.h>
#include <game/client/components/meow_minimap.h>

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

TEST(MeowMinimap, SmoothProjection)
{
	const Meow::CMapView View{vec2(80, 52), vec2(48, 80), 4};
	EXPECT_EQ(View.Project(vec2(0, 0)), View.m_Center);
	EXPECT_EQ(View.Project(vec2(32, -64)), vec2(84, 44));
	EXPECT_EQ(View.TileCorner(1, 2), vec2(78, 50));
	EXPECT_EQ(View.TileCorner(2, 3), vec2(82, 54));
	const Meow::CMapView Shifted{View.m_Center, View.m_World + vec2(8, 0), 4};
	EXPECT_EQ(Shifted.TileCorner(1, 2), vec2(77, 50));
}

TEST(MeowMinimap, FrontHazardsAndLayerControls)
{
	using Meow::EMapTile;
	using Meow::MapTile;
	EXPECT_EQ(MapTile(TILE_SOLID, TILE_AIR, true, true), EMapTile::WALL);
	EXPECT_EQ(MapTile(TILE_NOHOOK, TILE_AIR, true, true), EMapTile::NOHOOK);
	EXPECT_EQ(MapTile(TILE_SOLID, TILE_FREEZE, true, true), EMapTile::ICE);
	EXPECT_EQ(MapTile(TILE_DFREEZE, TILE_AIR, false, true), EMapTile::ICE);
	EXPECT_EQ(MapTile(TILE_AIR, TILE_LFREEZE, true, true), EMapTile::ICE);
	EXPECT_EQ(MapTile(TILE_AIR, TILE_DEATH, false, true), EMapTile::DEATH);
	EXPECT_EQ(MapTile(TILE_SOLID, TILE_FREEZE, true, false), EMapTile::WALL);
	EXPECT_EQ(MapTile(TILE_NOHOOK, TILE_AIR, false, true), EMapTile::AIR);
	EXPECT_EQ(MapTile(TILE_DEATH, TILE_AIR, false, false), EMapTile::AIR);
}
