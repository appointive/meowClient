#ifndef GAME_CLIENT_COMPONENTS_MEOW_GAP_H
#define GAME_CLIENT_COMPONENTS_MEOW_GAP_H

#include <base/vmath.h>

#include <game/gamecore.h>

#include <algorithm>
#include <cmath>

namespace Meow
{
	struct CGap
	{
		vec2 m_Center = vec2(0, 0);
		int m_Width = 0;
	};

	// Look for a vertical lane bounded on both sides. Check the tee's full
	// horizontal approach, then the shaft at the center of the opening.
	template<typename F>
	CGap FindGap(vec2 Pos, vec2 Aim, int Width, int Height, float LockedX, F Blocked)
	{
		const auto Tile = [](float V) { return (int)std::floor(V / 32); };
		const int X = Tile(Pos.x);
		const int Y = Tile(Pos.y);
		constexpr float Radius = CCharacterCore::PhysicalSize() * 0.5f;
		CGap Best;
		if(X < 0 || X >= Width || Y < 0 || Y >= Height)
			return Best;

		auto Clear = [&](int Left, int Right, int Top, int Bottom) {
			if(Left < 0 || Right >= Width || Top < 0 || Bottom >= Height)
				return false;
			for(int Row = Top; Row <= Bottom; ++Row)
				for(int Col = Left; Col <= Right; ++Col)
					if(Blocked(Col, Row))
						return false;
			return true;
		};
		const vec2 Direction = normalize(Aim);
		float BestScore = 1e6f;
		for(int Row = std::max(0, Y - 8); Row <= std::min(Height - 1, Y + 8); ++Row)
		{
			int Wall = -1;
			for(int Col = std::max(0, X - 9); Col <= std::min(Width - 1, X + 9); ++Col)
			{
				if(!Blocked(Col, Row))
					continue;
				const int Span = Col - Wall - 1;
				const float TargetX = (Wall + 1 + Col) * 16.0f;
				const bool Candidate = Wall >= 0 && Span >= 1 && Span <= 4;
				Wall = Col;
				if(!Candidate || std::abs(TargetX - Pos.x) > 6 * 32)
					continue;

				const vec2 Center(TargetX, Row * 32.0f + 16);
				const vec2 Delta = Center - Pos;
				const float Dist = length(Delta);
				const float Forward = dot(Direction, Delta);
				const bool Locked = TargetX == LockedX;
				if(!Locked && Forward < -32)
					continue;
				const float Score = Dist - 0.65f * Forward + Span * 3 - (Locked ? 512 : 0);
				if(Score >= BestScore)
					continue;
				if(!Clear(Tile(std::min(TargetX, Pos.x) - Radius), Tile(std::max(TargetX, Pos.x) + Radius),
					   Tile(Pos.y - Radius), Tile(Pos.y + Radius)))
					continue;

				const int Left = Tile(TargetX - Radius), Right = Tile(TargetX + Radius);
				if(!Clear(Left, Right, std::min(Row, Y), std::max(Row, Y)))
					continue;
				// Skip shallow notches with no room to move through.
				const int Beyond = Row + (Row < Y ? -1 : 1);
				if(!Clear(Left, Right, Beyond, Beyond) && (Row != Y || !Clear(Left, Right, Row - 1, Row - 1)))
					continue;
				Best = {Center, Span};
				BestScore = Score;
			}
		}
		return Best;
	}

	// Simulate the three possible inputs for four ticks. Including the
	// residual speed in the score lets us brake before a one-tile opening.
	struct CGapMotion
	{
		float m_Accel;
		float m_MaxSpeed;
		float m_Friction;
		float m_Ramp;

		float NextSpeed(float Speed, int Direction) const
		{
			return Direction == 0 ? Speed * m_Friction : SaturatedAdd(-m_MaxSpeed, m_MaxSpeed, Speed, Direction * m_Accel);
		}

		int Direction(float Offset, float Speed) const
		{
			if(std::abs(Offset) <= 1 && std::abs(Speed) < 0.5f)
				return 0;
			float Best = 1e30f;
			int Action = 0;
			for(int Sequence = 0; Sequence < 81; ++Sequence)
			{
				int Code = Sequence;
				float X = Offset, V = Speed, Score = 0;
				for(int Tick = 0; Tick < 4; ++Tick)
				{
					const int Input = Code % 3 - 1;
					Code /= 3;
					V = NextSpeed(V, Input);
					X -= std::round(V * m_Ramp);
					Score += X * X * 0.15f + (Input ? 0.2f : 0.0f);
				}
				Score += X * X + V * V * 2;
				if(Score < Best)
				{
					Best = Score;
					Action = Sequence % 3 - 1;
				}
			}
			return Action;
		}
	};
}

#endif
