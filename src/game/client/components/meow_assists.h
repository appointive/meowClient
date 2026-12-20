#ifndef GAME_CLIENT_COMPONENTS_MEOW_ASSISTS_H
#define GAME_CLIENT_COMPONENTS_MEOW_ASSISTS_H

#include <base/vmath.h>

#include <algorithm>
#include <cmath>
#include <optional>

namespace Meow
{
	struct CAimSolution
	{
		vec2 m_Direction;
		vec2 m_Impact;
	};

	// Compare angles first, breaking ties in favor of the nearer tee.
	class CAimSelection
	{
		vec2 m_Cursor;
		float m_MinDot;
		float m_Range;
		int m_PreviousId;
		float m_BestAngle = 2 * pi;
		float m_BestDistance = 0.0f;

	public:
		int m_Id = -1;
		vec2 m_Direction = vec2(0, 0);
		vec2 m_Impact = vec2(0, 0);

		CAimSelection(vec2 Cursor, int Angle, float Range, int PreviousId = -1) :
			m_Cursor(normalize(Cursor)),
			m_MinDot(std::cos(Angle * pi / 180.0f)),
			m_Range(Range),
			m_PreviousId(PreviousId)
		{
		}

		template<typename F>
		void ConsiderShot(int Id, vec2 Delta, F FindShot)
		{
			const float Distance = length(Delta);
			if(Distance < 1 || Distance > m_Range || m_Cursor == vec2(0, 0))
				return;
			const float Alignment = dot(m_Cursor, Delta / Distance);
			if(Alignment < m_MinDot)
				return;

			// A small margin stops two crossing tees from exchanging the lock
			// every tick. Only simulate a tee that could improve the current shot.
			const float Angle = std::acos(std::clamp(Alignment, -1.0f, 1.0f));
			const float Score = Angle - (Id == m_PreviousId ? 2 * pi / 180.0f : 0);
			if(Score > m_BestAngle || (Score == m_BestAngle && Distance >= m_BestDistance))
				return;
			const auto Shot = FindShot();
			if(!Shot || Shot->m_Direction == vec2(0, 0) || dot(m_Cursor, Shot->m_Direction) < m_MinDot)
				return;
			m_Id = Id;
			m_Direction = Shot->m_Direction;
			m_Impact = Shot->m_Impact;
			m_BestAngle = Score;
			m_BestDistance = Distance;
		}

		template<typename F>
		void Consider(int Id, vec2 Delta, F IsReachable)
		{
			ConsiderShot(Id, Delta, [&]() -> std::optional<CAimSolution> {
				if(!IsReachable())
					return std::nullopt;
				return CAimSolution{normalize(Delta), Delta};
			});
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
