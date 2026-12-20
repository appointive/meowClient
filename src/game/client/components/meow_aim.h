#ifndef GAME_CLIENT_COMPONENTS_MEOW_AIM_H
#define GAME_CLIENT_COMPONENTS_MEOW_AIM_H

#include <game/gamecore.h>

#include <algorithm>
#include <cmath>
#include <optional>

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

	struct CShot
	{
		vec2 m_Direction;
		float m_Time;
	};

	struct CProjectilePath
	{
		float m_Speed;
		float m_Curvature;
		float m_Lifetime;

		int Steps() const
		{
			return std::clamp((int)(m_Lifetime * SERVER_TICK_SPEED), 0, SERVER_TICK_SPEED * 5);
		}

		vec2 Position(vec2 Origin, vec2 Aim, float Time) const
		{
			return CalcPos(Origin + Aim * HAMMER_OFFSET, Aim, m_Curvature, m_Speed, Time);
		}

		// Advance the target once per game tick. At the earliest crossing, refine
		// the time within that tick and subtract projectile drop before aiming.
		template<typename F>
		std::optional<CShot> Intercept(vec2 Delta, F Advance) const
		{
			if(m_Speed <= 0 || Steps() == 0 || length(Delta) < 1)
				return std::nullopt;
			if(length(Delta) <= HAMMER_OFFSET)
				return CShot{normalize(Delta), 0};
			for(int Tick = 1; Tick <= Steps(); ++Tick)
			{
				const vec2 Next = Advance();
				auto Offset = [&](float Fraction) {
					const float Time = (Tick - 1 + Fraction) / SERVER_TICK_SPEED;
					return mix(Delta, Next, Fraction) - Position(vec2(0, 0), vec2(0, 0), Time);
				};
				auto Reached = [&](float Fraction) {
					return length(Offset(Fraction)) <= HAMMER_OFFSET + m_Speed * (Tick - 1 + Fraction) / SERVER_TICK_SPEED;
				};
				if(Reached(1))
				{
					float Lo = 0, Hi = 1;
					for(int i = 0; i < 10; ++i)
					{
						const float Mid = (Lo + Hi) * 0.5f;
						if(Reached(Mid))
							Hi = Mid;
						else
							Lo = Mid;
					}
					return CShot{normalize(Offset(Hi)), (Tick - 1 + Hi) / SERVER_TICK_SPEED};
				}
				Delta = Next;
			}
			return std::nullopt;
		}

		// Walk the same tick-sized segments for the HUD and for the shot check.
		// A partial last segment avoids rejecting a target just in front of a wall.
		template<typename F>
		bool Trace(vec2 Origin, vec2 Aim, float Time, F Visit) const
		{
			vec2 Prev = Position(Origin, Aim, 0);
			for(int i = 1; i <= Steps() && (i - 1.0f) / SERVER_TICK_SPEED < Time; ++i)
			{
				const float End = std::min(Time, (float)i / SERVER_TICK_SPEED);
				const vec2 Next = Position(Origin, Aim, End);
				if(distance(Prev, Next) > 1024 || distance(Origin, Next) > 8192 || !Visit(Prev, Next, i))
					return false;
				Prev = Next;
			}
			return true;
		}
	};

	inline std::optional<CProjectilePath> ProjectilePath(int Weapon, const CTuningParams &Tune, bool Vanilla)
	{
		if(Weapon == WEAPON_GUN)
			return CProjectilePath{Tune.m_GunSpeed, Tune.m_GunCurvature, Tune.m_GunLifetime};
		if(Weapon == WEAPON_GRENADE)
			return CProjectilePath{Tune.m_GrenadeSpeed, Tune.m_GrenadeCurvature, Tune.m_GrenadeLifetime};
		if(Weapon == WEAPON_SHOTGUN && Vanilla)
			return CProjectilePath{Tune.m_ShotgunSpeed, Tune.m_ShotgunCurvature, Tune.m_ShotgunLifetime};
		return std::nullopt;
	}

	// The first segment is checked on the launch tick, before the tee moves.
	template<typename F>
	std::optional<vec2> HookIntercept(vec2 Delta, float Speed, float Range, F Advance)
	{
		if(Speed <= 0 || Range < HOOK_START)
			return std::nullopt;
		float End = HOOK_START;
		for(int Tick = 0; Tick < SERVER_TICK_SPEED && End < Range; ++Tick)
		{
			const float Start = End;
			End = std::min(Range, Start + Speed);
			const float Distance = length(Delta);
			if(Distance <= End && Distance > Start - (CCharacterCore::PhysicalSize() + 2))
				return Delta;
			if(End < Range)
				Delta = Advance();
		}
		return std::nullopt;
	}
}

#endif
