#ifndef GAME_CLIENT_COMPONENTS_MEOW_MINIMAP_H
#define GAME_CLIENT_COMPONENTS_MEOW_MINIMAP_H

#include <base/color.h>
#include <base/vmath.h>

#include <game/mapitems.h>

#include <span>

class CCollision;
class CUIRect;
class CUi;
class IGraphics;

namespace Meow
{
	struct CMapMarker
	{
		vec2 m_Delta;
		ColorRGBA m_Color;
		bool m_Frozen;
	};

	// Keep tile boundaries and interpolated positions in the same coordinate system.
	struct CMapView
	{
		vec2 m_Center;
		vec2 m_World;
		float m_TileSize;

		vec2 Project(vec2 Delta) const { return m_Center + Delta * (m_TileSize / 32.0f); }
		vec2 TileCorner(int X, int Y) const { return Project(vec2(X * 32.0f, Y * 32.0f) - m_World); }
	};

	enum class EMapTile
	{
		AIR,
		WALL,
		NOHOOK,
		ICE,
		DEATH
	};

	inline EMapTile MapTile(int Game, int Front, bool Terrain, bool Hazards)
	{
		if(Hazards)
		{
			for(int Tile : {Front, Game})
			{
				if(Tile == TILE_DEATH)
					return EMapTile::DEATH;
				if(Tile == TILE_FREEZE || Tile == TILE_DFREEZE || Tile == TILE_LFREEZE)
					return EMapTile::ICE;
			}
		}
		if(Terrain && Game == TILE_SOLID)
			return EMapTile::WALL;
		if(Terrain && Game == TILE_NOHOOK)
			return EMapTile::NOHOOK;
		return EMapTile::AIR;
	}

	inline const ColorRGBA MAP_WALL(0x526388);
	inline const ColorRGBA MAP_NOHOOK(0x9384c7);
	inline const ColorRGBA MAP_ICE(0x4abde8);
	inline const ColorRGBA MAP_DEATH(0xff686d);
	inline const ColorRGBA MAP_REACH(0x36ffc2);
	inline const ColorRGBA MAP_BLOCKED(0xffc94a);
	inline const ColorRGBA MAP_FAR(0xff5996);
	inline const ColorRGBA MAP_DISABLED(0xadb8d1);

	vec2 MinimapSize();
	void DrawMinimap(IGraphics *pG, CUi *pUi, const CUIRect &Area, const CCollision *pCollision, vec2 World, vec2 Aim, std::span<const CMapMarker> Markers);
	void DrawMinimapPreview(IGraphics *pG, CUi *pUi, const CUIRect &Area);
}

#endif
