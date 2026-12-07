#include "Controller/CustomizeCharacterEditorController.h"

#include "Data/BattleSetupData.h"
#include "Data/CharacterDataLoader.h"
#include "Data/CharacterDataSaver.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <system_error>
#include <vector>

namespace
{
constexpr const char *CharacterDataRootPath = "assets/CharacterData";
constexpr const char *AttackDataRootPath = "assets/AttackData";
constexpr const char *CharacterSlotGroupLabels[] = {"Ground", "Air", "Special"};
constexpr AttackButtonId AttackButtonValues[] = {AttackButtonId::AttackA, AttackButtonId::AttackB,
												 AttackButtonId::AttackX, AttackButtonId::AttackY};
constexpr const char *AttackButtonLabels[] = {"A", "B", "X", "Y"};


/// <summary>
/// CustomizeCharacterAttackSlotGroup を配列アクセス用の番号へ変換する。
/// </summary>
/// <param name="group">変換するキャラクター側の技スロット種別。</param>
/// <returns>Ground=0, Air=1, Special=2。</returns>
int ToCharacterSlotGroupIndex(CustomizeCharacterAttackSlotGroup group)
{
	return static_cast<int>(group);
}

/// <summary>
/// 攻撃ボタンを UI 用の短い表示名へ変換する。
/// </summary>
/// <param name="button">表示する攻撃ボタン。</param>
/// <returns>A / B / X / Y の短縮名。</returns>
const char *ToAttackButtonShortLabel(AttackButtonId button)
{
	for (int index = 0; index < static_cast<int>(std::size(AttackButtonValues)); ++index)
	{
		if (AttackButtonValues[index] == button)
		{
			return AttackButtonLabels[index];
		}
	}

	return "-";
}

/// <summary>
/// 攻撃候補 JSON のパスから、assets/AttackData 基準の拡張子なし ID を作る。
/// </summary>
/// <param name="attackPath">実際の AttackData JSON パス。</param>
/// <returns>AttackList.json に保存する attackDataId。</returns>
std::string BuildAttackDataIdFromPath(const std::filesystem::path &attackPath)
{
	std::error_code errorCode;
	std::filesystem::path relativePath = std::filesystem::relative(attackPath, AttackDataRootPath, errorCode);

	if (errorCode)
	{
		relativePath = attackPath.filename();
	}

	relativePath.replace_extension();

	return relativePath.generic_string();
}
} // namespace




void CustomizeCharacterEditorController::PrepareAttackPicker()
{
	// キャラクター編集で使う前後それぞれの候補を用意する。
	for (const bool back : {false, true})
	{
		for (int index = 0; index < ThrowSlotCount; ++index)
		{
			ThrowSlotData slot;
			throwNames[back][index] = LoadThrowSlot(BuildThrowSlotId(back, index), slot) ? slot.displayName : "";
		}
	}

	attackPickerItems.clear();
	const std::filesystem::path rootPath(AttackDataRootPath);
	std::error_code errorCode;

	if (std::filesystem::exists(rootPath, errorCode))
	{
		for (const std::filesystem::directory_entry &entry :
			 std::filesystem::recursive_directory_iterator(rootPath, errorCode))
		{
			if (errorCode)
			{
				break;
			}

			if (!entry.is_regular_file(errorCode) || entry.path().extension() != ".json")
			{
				continue;
			}

			const std::string attackDataId = BuildAttackDataIdFromPath(entry.path());
			if (attackDataId.starts_with("Throw/"))
			{
				continue;
			}

			AttackData attackData;

			if (!CharacterDataLoader::LoadAttackData(attackDataId, attackData))
			{
				continue;
			}

			attackPickerItems.push_back(std::move(attackData));
		}
	}

	std::sort(attackPickerItems.begin(), attackPickerItems.end(),
			  [](const AttackData &lhs, const AttackData &rhs)
			  {
				  return lhs.attackDataId < rhs.attackDataId;
			  });
}

const std::vector<AttackData> &CustomizeCharacterEditorController::GetAttackPickerItems() const
{
	return attackPickerItems;
}

const AttackData *CustomizeCharacterEditorController::FindAttack(const std::string &id) const
{
	const auto found = std::find_if(attackPickerItems.begin(), attackPickerItems.end(),
		[&id](const AttackData &attack)
		{
			return attack.attackDataId == id;
		});

	return found == attackPickerItems.end() ? nullptr : &*found;
}

std::string CustomizeCharacterEditorController::BuildCharacterId(int slotIndex) const
{
	return BattleSetup::BuildCharacterSlotId(slotIndex);
}

std::string CustomizeCharacterEditorController::BuildCharacterFolderPath(int slotIndex) const
{
	return (std::filesystem::path(CharacterDataRootPath) / BuildCharacterId(slotIndex)).generic_string();
}


std::string CustomizeCharacterEditorController::SelectSlot(int slotIndex)
{
	selectedSlotIndex = std::clamp(slotIndex, 0, CharacterSlotCount - 1);
	editingFolderPath = BuildCharacterFolderPath(selectedSlotIndex);

	draftParameter = CharacterParameterData{};
	draftThrows = {};
	defaultLoadFailed = false;
	draftParameter.characterId = BuildCharacterId(selectedSlotIndex);
	draftParameter.characterName = "Character Slot " + std::to_string(selectedSlotIndex);

	for (int index = 0; index < AttackButtonSlotCount; ++index)
	{
		groundAttackSlotDrafts[index] = CreateAttackSlotDraft(CustomizeCharacterAttackSlotGroup::Ground, index);
		airAttackSlotDrafts[index] = CreateAttackSlotDraft(CustomizeCharacterAttackSlotGroup::Air, index);
		specialAttackSlotDrafts[index] = CreateAttackSlotDraft(CustomizeCharacterAttackSlotGroup::Special, index);
	}

	CharacterData loadedCharacter;

	const bool hasSavedData = std::filesystem::exists(std::filesystem::path(editingFolderPath) / "Parameter.json") ||
							  std::filesystem::exists(std::filesystem::path(editingFolderPath) / "AttackList.json");
	// 未保存の枠だけ初期設定を下書きへ読み込む。
	const bool loadedCompletely = CharacterDataLoader::LoadCharacterData(
		hasSavedData ? editingFolderPath : "assets/DefaultSettings/Character", loadedCharacter);
	defaultLoadFailed = !hasSavedData && !loadedCompletely;
	if (hasSavedData || loadedCompletely)
	{
		draftParameter = loadedCharacter.parameter;
		draftThrows = loadedCharacter.throws;
		draftParameter.characterId = BuildCharacterId(selectedSlotIndex);

		for (const CharacterAssignedAttackData &assignedAttack : loadedCharacter.attacks)
		{
			CustomizeCharacterAttackSlotGroup group = CustomizeCharacterAttackSlotGroup::Ground;

			if (assignedAttack.slotType == AttackSlotType::Special)
			{
				group = CustomizeCharacterAttackSlotGroup::Special;
			}
			else if (assignedAttack.slotUsableState == AttackUsableState::Air)
			{
				group = CustomizeCharacterAttackSlotGroup::Air;
			}

			std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &drafts = GetAttackSlotDrafts(group);

			for (CustomizeCharacterAttackSlotDraft &draft : drafts)
			{
				if (draft.button != assignedAttack.button)
				{
					continue;
				}

				draft.attackDataId = assignedAttack.attack.attackDataId;
				draft.attackDisplayName = assignedAttack.attack.displayName.empty() ? assignedAttack.attack.attackDataId
																					: assignedAttack.attack.displayName;
				break;
			}
		}
	}

	CopyCharacterNameToBuffer();
	RefreshAttackSlotNames();

	if (!hasSavedData)
	{
		return defaultLoadFailed ? "キャラクターの初期設定を読み込めませんでした。" : "新規キャラクターの下書きを作成しました。";
	}

	return loadedCompletely ? "Loaded existing character data."
							: "Loaded character draft with missing or invalid attack data.";
}


std::string CustomizeCharacterEditorController::SaveDraft()
{
	if (defaultLoadFailed)
	{
		return "キャラクターの初期設定を読み込めなかったため保存できません。";
	}

	// 編集対象のスロット番号と名前欄から、保存するIDと表示名を確定する。
	draftParameter.characterId = BuildCharacterId(selectedSlotIndex);
	draftParameter.characterName = characterNameBuffer.data();

	if (draftParameter.characterName.empty())
	{
		return "Character name is required.";
	}

	// 必須の通常技を確認し、空欄があれば不足している枠を通知する。
	std::string missingSlotName;

	if (!AreRequiredAttackSlotsFilled(missingSlotName))
	{
		return "Required slot is empty: " + missingSlotName;
	}

	// 前後の分類と保存済みの名前を照合する。
	for (const bool back : {false, true})
	{
		const auto& id = back ? draftThrows.back : draftThrows.front;
		bool assigned = false;
		for (int index = 0; index < ThrowSlotCount; ++index)
		{
			if (id == BuildThrowSlotId(back, index) && !throwNames[back][index].empty())
			{
				assigned = true;
				break;
			}
		}
		if (!assigned)
		{
			return back ? "後ろ投げを設定してください。" : "前投げを設定してください。";
		}
	}

	// 投げも含めて検証が通った後に、保存形式へ変換して書き出す。
	std::vector<CharacterAttackSlotData> attackSlots = BuildAttackSlotsForSave();

	if (CharacterDataSaver::SaveCharacterData(editingFolderPath, draftParameter, attackSlots, draftThrows))
	{
		return "Saved: " + editingFolderPath;
	}

	return "Character save failed.";
}

const std::array<std::string, ThrowSlotCount>& CustomizeCharacterEditorController::GetThrowNames(bool back) const
{
	return throwNames[back];
}

void CustomizeCharacterEditorController::AssignThrow(bool back, const std::string& id)
{
	auto& slot = back ? draftThrows.back : draftThrows.front;
	slot = id;
}

const CharacterThrowSlots& CustomizeCharacterEditorController::GetThrowSlots() const
{
	return draftThrows;
}

void CustomizeCharacterEditorController::RefreshSlotSummaries()
{
	for (int slotIndex = 0; slotIndex < CharacterSlotCount; ++slotIndex)
	{
		CustomizeCharacterSlotSummary &summary = slotSummaries[slotIndex];
		summary = CustomizeCharacterSlotSummary{};

		const std::filesystem::path characterFolder(BuildCharacterFolderPath(slotIndex));
		const bool hasSavedData = std::filesystem::exists(characterFolder / "Parameter.json") ||
								  std::filesystem::exists(characterFolder / "AttackList.json");
		if (!hasSavedData)
		{
			continue;
		}

		CharacterData loadedCharacter;
		CharacterDataLoader::LoadCharacterData(characterFolder.generic_string(), loadedCharacter);
		summary.hasSavedData = true;
		summary.characterName = loadedCharacter.parameter.characterName.empty()
									? BuildCharacterId(slotIndex)
									: loadedCharacter.parameter.characterName;

		for (const auto &assigned : loadedCharacter.attacks)
		{
			const int button = static_cast<int>(assigned.button) - static_cast<int>(AttackButtonId::AttackA);
			const int group = assigned.slotType == AttackSlotType::Special ? 2 :
				assigned.slotUsableState == AttackUsableState::Air ? 1 : 0;
			if (button >= 0 && button < AttackButtonSlotCount)
			{
				summary.attackNames[group][button] = assigned.attack.displayName;
			}
		}
	}
}

const CustomizeCharacterSlotSummary &CustomizeCharacterEditorController::GetSlotSummary(int slot) const
{
	return slotSummaries[slot];
}

void CustomizeCharacterEditorController::RefreshAttackSlotNames()
{
	for (CustomizeCharacterAttackSlotGroup group :
		 {CustomizeCharacterAttackSlotGroup::Ground, CustomizeCharacterAttackSlotGroup::Air,
		  CustomizeCharacterAttackSlotGroup::Special})
	{
		std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &drafts = GetAttackSlotDrafts(group);

		for (CustomizeCharacterAttackSlotDraft &draft : drafts)
		{
			if (draft.attackDataId.empty())
			{
				draft.attackDisplayName.clear();
				continue;
			}

			AttackData attackData;

			if (CharacterDataLoader::LoadAttackData(draft.attackDataId, attackData))
			{
				draft.attackDisplayName = attackData.displayName.empty() ? draft.attackDataId : attackData.displayName;
			}
			else
			{
				draft.attackDisplayName = draft.attackDataId;
			}
		}
	}
}

void CustomizeCharacterEditorController::AssignAttackToCurrentSlot(const std::string &attackDataId,
																   const AttackData &attackData)
{
	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &drafts =
		GetAttackSlotDrafts(pickingSlotGroup);
	CustomizeCharacterAttackSlotDraft &draft = drafts[pickingSlotIndex];
	draft.attackDataId = attackDataId;
	draft.attackDisplayName = attackData.displayName.empty() ? attackDataId : attackData.displayName;
}

bool CustomizeCharacterEditorController::IsAttackCompatibleWithSlotGroup(CustomizeCharacterAttackSlotGroup group,
																		 const AttackData &attackData) const
{
	switch (group)
	{
	case CustomizeCharacterAttackSlotGroup::Air:
		return attackData.attackKind == AttackKind::Normal && attackData.usableState == AttackUsableState::Air;
	case CustomizeCharacterAttackSlotGroup::Special:
		return attackData.attackKind == AttackKind::Special && (attackData.usableState == AttackUsableState::Ground ||
																attackData.usableState == AttackUsableState::Air);
	case CustomizeCharacterAttackSlotGroup::Ground:
	default:
		return attackData.attackKind == AttackKind::Normal && attackData.usableState == AttackUsableState::Ground;
	}
}

std::array<CustomizeCharacterAttackSlotDraft, CustomizeCharacterEditorController::AttackButtonSlotCount> &
CustomizeCharacterEditorController::GetAttackSlotDrafts(CustomizeCharacterAttackSlotGroup group)
{
	switch (group)
	{
	case CustomizeCharacterAttackSlotGroup::Air:
		return airAttackSlotDrafts;
	case CustomizeCharacterAttackSlotGroup::Special:
		return specialAttackSlotDrafts;
	case CustomizeCharacterAttackSlotGroup::Ground:
	default:
		return groundAttackSlotDrafts;
	}
}

const std::array<CustomizeCharacterAttackSlotDraft, CustomizeCharacterEditorController::AttackButtonSlotCount> &
CustomizeCharacterEditorController::GetAttackSlotDrafts(CustomizeCharacterAttackSlotGroup group) const
{
	switch (group)
	{
	case CustomizeCharacterAttackSlotGroup::Air:
		return airAttackSlotDrafts;
	case CustomizeCharacterAttackSlotGroup::Special:
		return specialAttackSlotDrafts;
	case CustomizeCharacterAttackSlotGroup::Ground:
	default:
		return groundAttackSlotDrafts;
	}
}

const CharacterParameterData &CustomizeCharacterEditorController::GetDraftParameter() const
{
	return draftParameter;
}

/// <summary>キャラクター名入力用バッファを取得する。</summary>
/// <returns>保存時に使用する UTF-8 固定長バッファ。</returns>
std::array<char, CustomizeCharacterEditorController::CharacterNameBufferSize> &CustomizeCharacterEditorController::
	GetCharacterNameBuffer()
{
	return characterNameBuffer;
}

void CustomizeCharacterEditorController::SetPickingSlotGroup(CustomizeCharacterAttackSlotGroup group)
{
	pickingSlotGroup = group;
}

void CustomizeCharacterEditorController::SetPickingSlotIndex(int slotIndex)
{
	pickingSlotIndex = std::clamp(slotIndex, 0, AttackButtonSlotCount - 1);
}

CustomizeCharacterAttackSlotGroup CustomizeCharacterEditorController::GetPickingSlotGroup() const
{
	return pickingSlotGroup;
}

int CustomizeCharacterEditorController::GetPickingSlotIndex() const
{
	return pickingSlotIndex;
}

CustomizeCharacterAttackSlotDraft CustomizeCharacterEditorController::CreateAttackSlotDraft(
	CustomizeCharacterAttackSlotGroup group, int slotIndex) const
{
	const int clampedIndex = std::clamp(slotIndex, 0, AttackButtonSlotCount - 1);
	const AttackButtonId button = AttackButtonValues[clampedIndex];
	const std::string buttonText = ToAttackButtonShortLabel(button);

	CustomizeCharacterAttackSlotDraft draft;
	draft.button = button;

	switch (group)
	{
	case CustomizeCharacterAttackSlotGroup::Air:
		draft.slotId = std::string("AirAttack") + buttonText;
		draft.slotType = AttackSlotType::Normal;
		draft.slotUsableState = AttackUsableState::Air;
		break;
	case CustomizeCharacterAttackSlotGroup::Special:
		draft.slotId = std::string("Special") + buttonText;
		draft.slotType = AttackSlotType::Special;
		draft.slotUsableState = AttackUsableState::Unknown;
		break;
	case CustomizeCharacterAttackSlotGroup::Ground:
	default:
		draft.slotId = std::string("Attack") + buttonText;
		draft.slotType = AttackSlotType::Normal;
		draft.slotUsableState = AttackUsableState::Ground;
		break;
	}

	return draft;
}

std::vector<CharacterAttackSlotData> CustomizeCharacterEditorController::BuildAttackSlotsForSave() const
{
	std::vector<CharacterAttackSlotData> result;
	const auto appendSlots =
		[&result](const std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &drafts)
	{
		for (const CustomizeCharacterAttackSlotDraft &draft : drafts)
		{
			if (draft.attackDataId.empty())
			{
				continue;
			}

			CharacterAttackSlotData slot;
			slot.slotId = draft.slotId;
			slot.attackDataId = draft.attackDataId;
			slot.slotType = draft.slotType;
			slot.button = draft.button;
			slot.slotUsableState = draft.slotUsableState;
			result.push_back(slot);
		}
	};

	appendSlots(groundAttackSlotDrafts);
	appendSlots(airAttackSlotDrafts);
	appendSlots(specialAttackSlotDrafts);

	return result;
}

bool CustomizeCharacterEditorController::AreRequiredAttackSlotsFilled(std::string &outMissingSlotName) const
{
	const auto checkSlots =
		[&outMissingSlotName](const std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &drafts,
							  const char *groupName)
	{
		for (const CustomizeCharacterAttackSlotDraft &draft : drafts)
		{
			if (!draft.attackDataId.empty())
			{
				continue;
			}

			outMissingSlotName = std::string(groupName) + " " + ToAttackButtonShortLabel(draft.button);

			return false;
		}

		return true;
	};

	return checkSlots(groundAttackSlotDrafts, "Ground") && checkSlots(airAttackSlotDrafts, "Air");
}

void CustomizeCharacterEditorController::CopyCharacterNameToBuffer()
{
	characterNameBuffer.fill('\0');
	std::snprintf(characterNameBuffer.data(), characterNameBuffer.size(), "%s", draftParameter.characterName.c_str());
}
