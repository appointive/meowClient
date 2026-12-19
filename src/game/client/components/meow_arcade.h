#ifndef GAME_CLIENT_COMPONENTS_MEOW_ARCADE_H
#define GAME_CLIENT_COMPONENTS_MEOW_ARCADE_H

#include <algorithm>
#include <cmath>

// Simulation in board coordinates. A private sequence makes a round repeatable
// and keeps the arcade independent of game prediction and game randomness.
class CStarfall
{
	unsigned m_Seed = 1;
	float m_SpawnDelay = 0;
	int m_Spawned = 0;
	int m_NextSpark = 0;

	unsigned Random()
	{
		m_Seed = m_Seed * 1664525u + 1013904223u;
		return m_Seed >> 8;
	}

public:
	static constexpr float WIDTH = 640;
	static constexpr float HEIGHT = 320;
	static constexpr float PLAYER_Y = HEIGHT - 33;
	static constexpr float DURATION = 40;
	enum class EKind
	{
		STAR,
		MINE,
		SHIELD
	};
	struct CDrop
	{
		float m_X, m_Y, m_Speed;
		EKind m_Kind;
	};
	struct CSpark
	{
		float m_X, m_Y, m_Life;
		EKind m_Kind;
	};

	CDrop m_aDrops[20]{};
	CSpark m_aSparks[4]{};
	float m_X = WIDTH / 2;
	float m_Time = 0;
	float m_Shield = 0;
	float m_Hit = 0;
	int m_Lives = 3;
	int m_Score = 0;
	int m_Combo = 0;
	bool m_Started = false;

	bool Finished() const { return m_Lives == 0 || m_Time >= DURATION; }
	int Multiplier() const { return std::min(5, 1 + m_Combo / 4); }

	void Start(unsigned Seed)
	{
		*this = CStarfall();
		m_Seed = Seed;
		m_Started = true;
	}

	void Tick(float Delta, float Target)
	{
		if(!m_Started || Finished() || Delta <= 0)
			return;

		// Cap the step so a stalled window cannot skip a collision.
		const float Dt = std::min(Delta, 0.05f);
		m_Time = std::min(DURATION, m_Time + Dt);
		m_X += std::clamp(std::clamp(Target, 20.0f, WIDTH - 20.0f) - m_X, -780 * Dt, 780 * Dt);
		m_Shield = std::max(0.0f, m_Shield - Dt);
		m_Hit = std::max(0.0f, m_Hit - Dt);
		for(auto &Spark : m_aSparks)
			Spark.m_Life = std::max(0.0f, Spark.m_Life - Dt);

		m_SpawnDelay -= Dt;
		for(auto &Drop : m_aDrops)
		{
			if(Drop.m_Speed == 0)
			{
				if(m_SpawnDelay > 0)
					continue;
				m_SpawnDelay += 0.54f - 0.25f * m_Time / DURATION;
				++m_Spawned;
				Drop.m_Kind = m_Spawned % 19 == 0 ? EKind::SHIELD :
					      m_Spawned % 4 == 0  ? EKind::MINE :
								    EKind::STAR;
				Drop.m_X = 20 + Random() % 600;
				Drop.m_Y = -12;
				Drop.m_Speed = 122 + 2.8f * m_Time + Random() % 35;
			}

			Drop.m_Y += Dt * Drop.m_Speed;
			const float Dx = m_X - Drop.m_X;
			const float Dy = PLAYER_Y - Drop.m_Y;
			if(Dx * Dx + Dy * Dy < 29 * 29)
			{
				if(Drop.m_Kind == EKind::STAR)
				{
					++m_Combo;
					m_Score += 10 * Multiplier();
				}
				else if(Drop.m_Kind == EKind::SHIELD)
					m_Shield = 5;
				else if(m_Shield > 0)
					m_Score += 25;
				else
				{
					m_Hit = 0.36f;
					m_Combo = 0;
					--m_Lives;
				}
				m_aSparks[m_NextSpark] = {Drop.m_X, Drop.m_Y, 0.32f, Drop.m_Kind};
				m_NextSpark = (m_NextSpark + 1) % 4;
				Drop.m_Speed = 0;
				if(!m_Lives)
					break;
			}
			else if(Drop.m_Y > HEIGHT + 12)
			{
				if(Drop.m_Kind == EKind::STAR)
					m_Combo = 0;
				Drop.m_Speed = 0;
			}
		}
	}
};

#endif
