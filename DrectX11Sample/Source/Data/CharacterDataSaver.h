#pragma once

#include "Data/CharacterData.h"

#include <string>

class CharacterDataSaver
{
public:
	/// <summary>CharacterData を Parameter.json と AttackList.json に保存する。</summary>
	/// <param name="characterFolderPath">保存先。例: assets/CharacterData/CharacterSlot00。</param>
	/// <param name="parameter">キャラクター名や対戦用パラメータ。</param>
	/// <param name="attackSlots">キャラクターに割り当てる打撃技のスロット。</param>
	/// <param name="throws">前後の投げの割り当て。</param>
	/// <returns>両方の JSON を保存できた場合は true。</returns>
	static bool SaveCharacterData(
		const std::string& characterFolderPath,
		const CharacterParameterData& parameter,
		const std::vector<CharacterAttackSlotData>& attackSlots,
		const CharacterThrowSlots& throws);
};
