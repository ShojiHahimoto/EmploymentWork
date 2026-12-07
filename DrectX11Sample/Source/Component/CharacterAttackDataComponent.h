#pragma once

#include "Component/Component.h"
#include "Data/CharacterData.h"

#include <vector>

/// <summary>
/// 対戦中の System が参照する、キャラクターに割り当て済みの技データ。
/// </summary>
struct CharacterAttackDataComponent : public Component
{
	// 対戦中に技スロットIDから参照する、読み込み済みの割り当て技。
	std::vector<CharacterAssignedAttackData> attacks;
	// 前後の投げの割り当て。
	CharacterThrowSlots throws;

};
