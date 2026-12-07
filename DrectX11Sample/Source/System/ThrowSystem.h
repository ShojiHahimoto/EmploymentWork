#pragma once

#include "Core/World.h"

class ThrowSystem
{
public:
	static void QueueContact(World& world, const HitCollisionResult& contact, bool mutual);
	static void Update(World& world);
	static void UpdateAfterRoundEnd(World& world);
	static const char* GetMotionId(const World& world, GameObjectId playerId);
	static bool PredictAttackerExitSwap(const World& world);

	static constexpr char WaitMotion[] = "Common/ThrowWait";
	static constexpr char CaughtMotion[] = "Common/ThrownWait";
	static constexpr char EscapeMotion[] = "Common/ThrowTechEscape";
	static constexpr char CounteredMotion[] = "Common/ThrowTechCountered";
};
