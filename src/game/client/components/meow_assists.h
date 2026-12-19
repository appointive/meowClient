#ifndef GAME_CLIENT_COMPONENTS_MEOW_ASSISTS_H
#define GAME_CLIENT_COMPONENTS_MEOW_ASSISTS_H

#include <base/vmath.h>

#include <cmath>

namespace Meow
{
	// Compare angles first, breaking ties in favor of the nearer tee.
	class CAimSelection
	{
		vec2 m_Cursor;
		float m_MinDot;
		float m_Range;
		float m_BestDot = -2.0f;
		float m_BestDistance = 0.0f;

	public:
		int m_Id = -1;
		vec2 m_Direction = vec2(0, 0);

		CAimSelection(vec2 Cursor, int Angle, float Range) :
			m_Cursor(normalize(Cursor)),
			m_MinDot(std::cos(Angle * pi / 180.0f)),
			m_Range(Range)
		{
		}

		template<typename F>
		void Consider(int Id, vec2 Delta, F IsReachable)
		{
			const float Distance = length(Delta);
			if(Distance < 1.0f || Distance > m_Range || m_Cursor == vec2(0, 0))
				return;
			const vec2 Direction = Delta / Distance;
			const float Alignment = dot(m_Cursor, Direction);
			if(Alignment < m_MinDot || Alignment < m_BestDot ||
				(Alignment == m_BestDot && Distance >= m_BestDistance) || !IsReachable())
				return;
			m_Id = Id;
			m_Direction = Direction;
			m_BestDot = Alignment;
			m_BestDistance = Distance;
		}
	};

	class CAutoJump
	{
		bool m_Held = false;
		bool m_Grounded = false;

	public:
		bool Update(bool Held, bool Grounded)
		{
			const bool Jump = Held && (!m_Held || (Grounded && !m_Grounded));
			m_Held = Held;
			m_Grounded = Grounded;
			return Jump;
		}
	};
}

#endif
