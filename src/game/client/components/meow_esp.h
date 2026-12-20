#ifndef GAME_CLIENT_COMPONENTS_MEOW_ESP_H
#define GAME_CLIENT_COMPONENTS_MEOW_ESP_H

#include "meow_aim.h"

#include <game/client/ui_rect.h>

#include <algorithm>
#include <array>
#include <cmath>

class ITextRender;
class IGraphics;

namespace Meow
{
	inline vec2 EdgePosition(vec2 Offset, vec2 HalfView)
	{
		const float Factor = std::max({1.0f, std::abs(Offset.x) / HalfView.x, std::abs(Offset.y) / HalfView.y});
		return Offset / Factor;
	}

	// Place labels in priority order, leaving space for the minimap and tees.
	class CLabelLayout
	{
		std::array<CUIRect, 2 * MAX_CLIENTS + 6> m_aUsed;
		int m_Count = 0;
		CUIRect m_Bounds;

	public:
		explicit CLabelLayout(CUIRect Bounds) :
			m_Bounds(Bounds)
		{
		}

		void Reserve(CUIRect Rect)
		{
			if(m_Count < (int)m_aUsed.size())
				m_aUsed[m_Count++] = Rect;
		}

		std::optional<CUIRect> Place(vec2 Anchor, float Width, float Height)
		{
			if(Width + 6 > m_Bounds.w)
				return std::nullopt;
			const float X = std::clamp(Anchor.x - Width / 2, m_Bounds.x + 3, m_Bounds.x + m_Bounds.w - Width - 3);
			for(int Row : {0, 1, 2, -1, -2})
			{
				const float Y = Anchor.y + Row * (Height + 3);
				if(Y < m_Bounds.y + 2 || Y + Height > m_Bounds.y + m_Bounds.h - 2)
					continue;
				const CUIRect Rect{X, Y, Width, Height};
				if(std::none_of(m_aUsed.begin(), m_aUsed.begin() + m_Count, [&](const CUIRect &Used) {
					   return X < Used.x + Used.w + 2 && X + Width + 2 > Used.x &&
						  Y < Used.y + Used.h + 2 && Y + Height + 2 > Used.y;
				   }))
				{
					Reserve(Rect);
					return Rect;
				}
			}
			return std::nullopt;
		}
	};

	void DrawEspPreview(IGraphics *pG, ITextRender *pText, const CUIRect &Area, vec2 Aim);
}

#endif
