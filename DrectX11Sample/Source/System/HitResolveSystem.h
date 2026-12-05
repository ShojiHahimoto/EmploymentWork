#pragma once

#include "Core/GameObject.h"

class World;
struct HitCollisionResult;

enum class GuardType
{
	None,
	Stand,
	Crouch
};

class HitResolveSystem
{
public:
	static void Update(World& world);
	static void ApplyDamage(World& world, GameObjectId defenderId, int damage);
	static bool ShouldHoldDamage(const World& world, GameObjectId playerId);
	static void RestoreTrainingHealth(World& world);

private:
	static void MarkAttackAsHit(World& world, GameObjectId attackerId);
	static void ApplyHitstun(World& world, GameObjectId defenderId, int hitstunFrames);
	static void ApplyGuardstun(World& world, GameObjectId defenderId, int guardstunFrames, GuardType guardType);
	static void QueueHitReaction(World& world, const HitCollisionResult& result, bool guarded, bool defenderWasGrounded);
};
