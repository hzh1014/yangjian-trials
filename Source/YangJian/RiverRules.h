#pragma once

// Distances are in cm and refer to the player's capsule centre projected on the floor.
// Rendering, HUD and impact resolution must all use the same fixed bounds.
enum class ERiverStrike : unsigned char { Claw, Spout, Surge };

namespace River
{
	constexpr double FloorZ = 2400;
	constexpr double SpoutRadius = 175;
	constexpr double SurgeInner = 155;
	constexpr double SurgeOuter = 490;
	constexpr float RiseTime = 1.2f;
	constexpr float SinkTime = 1.35f;
	constexpr float BurstTime = .45f;
	constexpr double OuterRadius(ERiverStrike Move)
	{
		return Move==ERiverStrike::Surge ? SurgeOuter : SpoutRadius;
	}
	constexpr bool Flooded(ERiverStrike Move,double Distance)
	{
		if (Move==ERiverStrike::Spout) return Distance<=SpoutRadius;
		return Move==ERiverStrike::Surge && Distance>=SurgeInner && Distance<=SurgeOuter;
	}

	static_assert(!Flooded(ERiverStrike::Claw,0));
	static_assert(Flooded(ERiverStrike::Spout,175) && !Flooded(ERiverStrike::Spout,175.01));
	static_assert(!Flooded(ERiverStrike::Surge,154.99) && Flooded(ERiverStrike::Surge,155));
	static_assert(Flooded(ERiverStrike::Surge,490) && !Flooded(ERiverStrike::Surge,490.01));
}
