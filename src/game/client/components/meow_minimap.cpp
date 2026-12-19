#include "meow_minimap.h"

#include "meow_esp.h"

#include <base/str.h>

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/ui.h>
#include <game/collision.h>

#include <cmath>

namespace
{
	// A small sample course for the settings page, in tiles relative to the tee.
	int PreviewTile(int X, int Y)
	{
		if(Y == 7 && X > 3 && X < 10)
			return TILE_DEATH;
		if(Y == 4 && X < -6)
			return TILE_FREEZE;
		if((X <= -12 && Y >= 5) || (Y >= 8) || (Y >= 5 && X <= -7) ||
			(Y >= 2 && X >= -4 && X <= 3) || (Y >= 4 && X >= 10) ||
			(Y >= -4 && Y < -2 && X <= -9) || Y <= -10)
			return TILE_SOLID;
		if((Y >= -2 && Y <= -1 && X >= 6 && X <= 13) || (X <= -18 && Y >= -2))
			return TILE_NOHOOK;
		if((Y == -8 && X <= -12) || (Y == -9 && X <= 2))
			return TILE_FREEZE;
		return TILE_AIR;
	}

	void Rect(IGraphics *pG, float X, float Y, float W, float H, ColorRGBA Color)
	{
		pG->SetColor(Color);
		IGraphics::CQuadItem Item(X, Y, W, H);
		pG->QuadsDrawTL(&Item, 1);
	}

	void Terrain(IGraphics *pG, const CCollision *pCollision, const Meow::CMapView &View, const CUIRect &Area)
	{
		using Meow::EMapTile;
		const float Scale = View.m_TileSize;
		const int X0 = (int)std::floor(View.m_World.x / 32 - Area.w / (2 * Scale));
		const int Y0 = (int)std::floor(View.m_World.y / 32 - Area.h / (2 * Scale));
		const int X1 = X0 + (int)std::ceil(Area.w / Scale) + 1;
		const int Y1 = Y0 + (int)std::ceil(Area.h / Scale) + 1;
		if(g_Config.m_MeowMapGrid)
		{
			const ColorRGBA Grid(0.61f, 0.76f, 1, 0.105f);
			for(int X = X0; X < X1; ++X)
				if(X % 5 == 0)
					Rect(pG, View.TileCorner(X, 0).x, Area.y, 0.65f, Area.h, Grid);
			for(int Y = Y0; Y < Y1; ++Y)
				if(Y % 5 == 0)
					Rect(pG, Area.x, View.TileCorner(0, Y).y, Area.w, 0.65f, Grid);
		}
		if(!g_Config.m_MeowMapTerrain && !g_Config.m_MeowMapHazards)
			return;

		auto TileAt = [&](int X, int Y) {
			if(!pCollision)
				return Meow::MapTile(PreviewTile(X, Y), TILE_AIR, g_Config.m_MeowMapTerrain, g_Config.m_MeowMapHazards);
			if(X < 0 || Y < 0 || X >= pCollision->GetWidth() || Y >= pCollision->GetHeight())
				return EMapTile::AIR;
			const int Index = Y * pCollision->GetWidth() + X;
			return Meow::MapTile(pCollision->GetTileIndex(Index), pCollision->GetFrontTileIndex(Index), g_Config.m_MeowMapTerrain, g_Config.m_MeowMapHazards);
		};
		// Only sample the visible window. Merge adjacent tiles into horizontal runs.
		for(int Y = Y0; Y < Y1; ++Y)
		{
			int Start = X0;
			EMapTile Tile = TileAt(X0, Y);
			for(int X = X0 + 1; X <= X1; ++X)
			{
				const EMapTile Next = X == X1 ? EMapTile::AIR : TileAt(X, Y);
				if(Next == Tile)
					continue;
				if(Tile != EMapTile::AIR)
				{
					const vec2 A = View.TileCorner(Start, Y);
					const vec2 B = View.TileCorner(X, Y + 1);
					const ColorRGBA Color = Tile == EMapTile::WALL   ? Meow::MAP_WALL :
								Tile == EMapTile::NOHOOK ? Meow::MAP_NOHOOK :
								Tile == EMapTile::ICE    ? Meow::MAP_ICE :
											   Meow::MAP_DEATH;
					Rect(pG, A.x, A.y, B.x - A.x, B.y - A.y, Color);
				}
				Tile = Next;
				Start = X;
			}
		}
	}

	void Pointer(IGraphics *pG, vec2 Pos, vec2 Dir, float Size, ColorRGBA Color)
	{
		const vec2 Side(-Dir.y, Dir.x);
		pG->SetColor(Color);
		IGraphics::CFreeformItem Arrow(Pos + Dir * Size, Pos - Dir * Size * 0.68f + Side * Size * 0.74f,
			Pos - Dir * Size * 0.68f - Side * Size * 0.74f, Pos - Dir * Size * 0.28f);
		pG->QuadsDrawFreeform(&Arrow, 1);
	}
}

vec2 Meow::MinimapSize()
{
	const float Width = g_Config.m_MeowMapSize;
	return vec2(Width, std::round((Width - 8) * 0.62f) + 24);
}

void Meow::DrawMinimap(IGraphics *pG, CUi *pUi, const CUIRect &Area, const CCollision *pCollision, vec2 World, vec2 Aim, std::span<const CMapMarker> Markers)
{
	const ColorRGBA Ink(0x080e21);
	const ColorRGBA White(0xf6fbff);
	const ColorRGBA Soft(0xbac8e7);
	Area.Draw(ColorRGBA(0x455679), IGraphics::CORNER_ALL, 7);
	CUIRect Frame, Viewport, Footer;
	Area.Margin(1, &Frame);
	Frame.Draw(Ink, IGraphics::CORNER_ALL, 6);
	Area.Margin(4, &Viewport);
	Viewport.HSplitBottom(16, &Viewport, &Footer);
	const CMapView View{Viewport.Center(), World, Viewport.w / g_Config.m_MeowMapTiles};
	pUi->ClipEnable(&Viewport);
	pG->TextureClear();
	pG->QuadsBegin();
	Rect(pG, Viewport.x, Viewport.y, Viewport.w, Viewport.h, ColorRGBA(0x141f39));
	Terrain(pG, pCollision, View, Viewport);

	auto Dot = [&](vec2 Pos, float Radius, ColorRGBA Color) {
		pG->SetColor(Color);
		pG->DrawCircle(Pos.x, Pos.y, Radius, 20);
	};
	const vec2 Bounds(Viewport.w / 2 - 5, Viewport.h / 2 - 5);
	int Count = 0;
	for(auto It = Markers.rbegin(); It != Markers.rend(); ++It)
	{
		const vec2 Pos = View.Project(It->m_Delta);
		const vec2 Delta = Pos - View.m_Center;
		if(std::abs(Delta.x) > Bounds.x || std::abs(Delta.y) > Bounds.y)
		{
			if(!g_Config.m_MeowMapArrows)
				continue;
			const vec2 Edge = View.m_Center + EdgePosition(Delta, Bounds);
			Dot(Edge, 5, Ink);
			Pointer(pG, Edge, normalize(Delta), 4, It->m_Color);
		}
		else
		{
			Dot(Pos, 4.5f, Ink);
			if(It->m_Frozen)
				Dot(Pos, 3.9f, MAP_ICE);
			Dot(Pos, It->m_Frozen ? 2.4f : 3.1f, It->m_Color);
		}
		++Count;
	}
	Dot(View.m_Center, 9.5f, White.WithAlpha(0.13f));
	Dot(View.m_Center, 7, Ink);
	Pointer(pG, View.m_Center, Aim, 5.7f, White);
	pG->QuadsEnd();
	pUi->ClipDisable();

	// The scale bar follows zoom. Keep captions outside the playfield.
	const float Bar = View.m_TileSize * 5;
	const float Y = Footer.Center().y + 1;
	pG->TextureClear();
	pG->QuadsBegin();
	Rect(pG, Footer.x + 3, Y, Bar, 1, Soft);
	for(float X : {Footer.x + 3, Footer.x + 3 + Bar})
		Rect(pG, X, Y - 2, 1, 4, Soft);
	pG->QuadsEnd();
	CUIRect Scale, Players;
	Footer.y += 1;
	Footer.VSplitLeft(Bar + 8, nullptr, &Footer);
	Footer.VSplitLeft(31, &Scale, &Players);
	Players.VSplitRight(3, &Players, nullptr);
	SLabelProperties Props;
	Props.SetColor(Soft);
	pUi->DoLabel(&Scale, "5 tiles", 9, TEXTALIGN_ML, Props);
	char aCount[32];
	str_format(aCount, sizeof(aCount), "%d %s", Count, Count == 1 ? "tee" : "tees");
	pUi->DoLabel(&Players, aCount, 9, TEXTALIGN_MR, Props);
}

void Meow::DrawMinimapPreview(IGraphics *pG, CUi *pUi, const CUIRect &Area)
{
	const vec2 Size = MinimapSize();
	const vec2 Pos = Area.Center() - Size / 2;
	const vec2 Cursor = pUi->MousePos() - Area.Center();
	const vec2 Aim = pUi->MouseHovered(&Area) && length(Cursor) > 1 ? normalize(Cursor) : direction(-0.45f);
	const CMapMarker aMarkers[] = {
		{vec2(-5, -2) * 32, MAP_REACH, false},
		{vec2(8, 2) * 32, MAP_BLOCKED, false},
		{vec2(-12, 3) * 32, MAP_FAR, true},
		{vec2(15, -6) * 32, MAP_FAR, false},
		{vec2(-26, -6) * 32, MAP_FAR, false}};
	const int Count = std::min(g_Config.m_MeowEspLimit, (int)std::size(aMarkers));
	DrawMinimap(pG, pUi, {Pos.x, Pos.y, Size.x, Size.y}, nullptr, vec2(16, 16), Aim, std::span(aMarkers).first(Count));
}
