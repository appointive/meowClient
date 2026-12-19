#ifndef GAME_CLIENT_COMPONENTS_MEOW_ESP_H
#define GAME_CLIENT_COMPONENTS_MEOW_ESP_H

#include <base/vmath.h>

#include <game/gamecore.h>

#include <algorithm>
#include <cmath>

class CUIRect;
class IGraphics;

namespace Meow
{
	// A hammer searches half a character radius around its offset strike point.
	// FindEntities also adds the target's proximity radius to that distance.
	constexpr float HAMMER_OFFSET = CCharacterCore::PhysicalSize() * 0.75f;
	constexpr float HAMMER_RADIUS = CCharacterCore::PhysicalSize() * 1.5f;
	constexpr float HOOK_START = CCharacterCore::PhysicalSize() * 1.5f;

	inline bool InHammerArea(vec2 Delta, vec2 Aim)
	{
		return length(Delta - Aim * HAMMER_OFFSET) < HAMMER_RADIUS;
	}

	inline vec2 EdgePosition(vec2 Offset, vec2 HalfView)
	{
		const float Factor = std::max({1.0f, std::abs(Offset.x) / HalfView.x, std::abs(Offset.y) / HalfView.y});
		return Offset / Factor;
	}

	inline vec2 RadarPosition(vec2 Delta, float Range, float Radius)
	{
		return Delta * (Radius / std::max({1.0f, Range, length(Delta)}));
	}

	void DrawEspPreview(IGraphics *pG, const CUIRect &Area, vec2 Aim);
}

#endif
