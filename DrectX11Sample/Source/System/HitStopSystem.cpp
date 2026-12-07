#include "System/HitStopSystem.h"

#include "Data/AttackData.h"
#include "Core/World.h"

namespace
{
	constexpr HitStopFrameSettings DefaultFrameSettings
	{
		3,
		6,
		9,
		11
	};
}

void HitStopSystem::Update(World& world)
{
	world.AdvanceHitStopFrame();
}

void HitStopSystem::RequestFromResolvedHit(
	World& world,
	const HitCollisionResult& result,
	bool guarded,
	bool mutualHit)
{
	// 接触結果を停止段階に分類し、対応するフレーム数で停止を要求する。
	const HitStopLevel level = DecideHitStopLevel(result, guarded, mutualHit);
	world.RequestHitStop(level, GetHitStopFrames(level));
}

int HitStopSystem::GetHitStopFrames(HitStopLevel level)
{
	const HitStopFrameSettings& settings = GetFrameSettings();

	// 段階に対応する停止フレーム数を返す。未指定・未対応の段階は通常進行として0フレームを返す。
	switch (level)
	{
	case HitStopLevel::Guard:
		return settings.guardFrames;
	case HitStopLevel::NormalAttack:
		return settings.normalAttackFrames;
	case HitStopLevel::SpecialAttack:
		return settings.specialAttackFrames;
	case HitStopLevel::Clash:
		return settings.clashFrames;
	case HitStopLevel::None:
	default:
		return 0;
	}
}

const HitStopFrameSettings& HitStopSystem::GetFrameSettings()
{
	return DefaultFrameSettings;
}

HitStopLevel HitStopSystem::DecideHitStopLevel(
	const HitCollisionResult& result,
	bool guarded,
	bool mutualHit)
{
	// 相打ち、ガードの順に、技種別より優先して判定する。
	if (mutualHit)
	{
		return HitStopLevel::Clash;
	}

	if (guarded)
	{
		return HitStopLevel::Guard;
	}

	// どちらでもなければ、ヒットした技の種別で停止段階を選ぶ。
	if (result.attackKind == AttackKind::Special)
	{
		return HitStopLevel::SpecialAttack;
	}

	return HitStopLevel::NormalAttack;
}
