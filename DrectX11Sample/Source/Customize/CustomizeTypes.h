#pragma once

#include "Data/AttackData.h"

#include <string>
#include <array>

enum class CustomizeMode
{
	MainMenu,
	AttackCategorySelect,
	AttackSlotSelect,
	AttackEditor,
	MotionEditor,
	CommonMotionSelect,
	CharacterSlotSelect,
	CharacterEditor,
	AttackPicker
};

enum class CustomizeAttackCategory
{
	Ground,
	Air,
	Special
};

enum class CustomizeCharacterAttackSlotGroup
{
	Ground,
	Air,
	Special
};

/// <summary>
/// 技スロット一覧に表示する、保存済み AttackData の概要を保持する。
/// </summary>
struct CustomizeAttackSlotSummary
{
	// 保存済みの技データを表示できる枠ならtrue。
	bool hasSavedData = false;
	// 一覧に出す技名。
	std::string displayName;
	// 一覧に出す発生・持続・硬直の値。
	AttackFrameData frame;
};

/// <summary>
/// キャラクタースロット一覧に表示する、保存済み CharacterData の概要を保持する。
/// </summary>
struct CustomizeCharacterSlotSummary
{
	// 保存済みのキャラクターを表示できる枠ならtrue。
	bool hasSavedData = false;
	// スロットに表示するキャラクター名。
	std::string characterName;
	// 地上・空中・必殺技の各段に表示するABXYの技名。
	std::array<std::array<std::string, 4>, 3> attackNames;
};

/// <summary>
/// キャラクター編集画面で一時的に保持する技スロット割り当て。
/// </summary>
struct CustomizeCharacterAttackSlotDraft
{
	// キャラクター内で割り当て枠を識別するID。
	std::string slotId;
	// 選択した技の保存用ID。
	std::string attackDataId;
	// 選択した技を画面に表示する名前。
	std::string attackDisplayName;
	// 通常技または必殺技の枠種別。
	AttackSlotType slotType = AttackSlotType::Normal;
	// この枠の技を出す攻撃ボタン。
	AttackButtonId button = AttackButtonId::None;
	// 枠が要求する地上・空中の使用条件。
	AttackUsableState slotUsableState = AttackUsableState::Ground;
};
