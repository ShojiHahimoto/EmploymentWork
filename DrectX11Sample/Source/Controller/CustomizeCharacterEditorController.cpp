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




/// <summary>技候補をファイルから準備する。描画では準備済み候補だけを参照する。</summary>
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

/// <summary>ロードワーカーで準備した作成済み技を取得する。</summary>
/// <returns>分類で絞る前の候補一覧。</returns>
const std::vector<AttackData> &CustomizeCharacterEditorController::GetAttackPickerItems() const
{
	return attackPickerItems;
}

/// <summary>準備済み候補から指定の技を検索する。</summary>
/// <param name="id">保存済みの技ID。</param>
/// <returns>見つかった技。存在しない場合は nullptr。</returns>
const AttackData *CustomizeCharacterEditorController::FindAttack(const std::string &id) const
{
	const auto found = std::find_if(attackPickerItems.begin(), attackPickerItems.end(),
		[&id](const AttackData &attack)
		{
			return attack.attackDataId == id;
		});

	return found == attackPickerItems.end() ? nullptr : &*found;
}

/// <summary>キャラクタースロット番号から CharacterData フォルダ名に使う ID を作る。</summary>
/// <param name="slotIndex">キャラクタースロット番号。</param>
/// <returns>CharacterSlot00 のような固定桁の ID。</returns>
std::string CustomizeCharacterEditorController::BuildCharacterId(int slotIndex) const
{
	return BattleSetup::BuildCharacterSlotId(slotIndex);
}

/// <summary>キャラクタースロット番号から CharacterData 保存フォルダを作る。</summary>
/// <param name="slotIndex">キャラクタースロット番号。</param>
/// <returns>assets/CharacterData 配下の保存フォルダパス。</returns>
std::string CustomizeCharacterEditorController::BuildCharacterFolderPath(int slotIndex) const
{
	return (std::filesystem::path(CharacterDataRootPath) / BuildCharacterId(slotIndex)).generic_string();
}


/// <summary>選択したキャラクタースロットを編集用 draft に読み込む。</summary>
/// <param name="slotIndex">編集するキャラクタースロット番号。</param>
/// <returns>ユーザー表示用の処理結果メッセージ。</returns>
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


/// <summary>キャラクター編集バッファの内容を CharacterData JSON として保存する。</summary>
/// <returns>ユーザー表示用の処理結果メッセージ。</returns>
std::string CustomizeCharacterEditorController::SaveDraft()
{
	if (defaultLoadFailed)
	{
		return "キャラクターの初期設定を読み込めなかったため保存できません。";
	}

	draftParameter.characterId = BuildCharacterId(selectedSlotIndex);
	draftParameter.characterName = characterNameBuffer.data();

	if (draftParameter.characterName.empty())
	{
		return "Character name is required.";
	}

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

	std::vector<CharacterAttackSlotData> attackSlots = BuildAttackSlotsForSave();

	if (CharacterDataSaver::SaveCharacterData(editingFolderPath, draftParameter, attackSlots, draftThrows))
	{
		return "Saved: " + editingFolderPath;
	}

	return "Character save failed.";
}

/// <summary>指定方向の投げ候補名を返す。</summary>
/// <param name="back">後ろ投げならtrue。</param>
/// <returns>枠順の名前一覧。空文字は未作成枠。</returns>
const std::array<std::string, ThrowSlotCount>& CustomizeCharacterEditorController::GetThrowNames(bool back) const
{
	return throwNames[back];
}

/// <summary>指定方向の投げ枠にスロットIDを設定する。</summary>
/// <param name="back">後ろ投げならtrue。</param>
/// <param name="id">設定する投げスロットID。</param>
void CustomizeCharacterEditorController::AssignThrow(bool back, const std::string& id)
{
	auto& slot = back ? draftThrows.back : draftThrows.front;
	slot = id;
}

/// <summary>前後の投げの下書きを取得する。</summary>
/// <returns>現在の投げ割り当て。</returns>
const CharacterThrowSlots& CustomizeCharacterEditorController::GetThrowSlots() const
{
	return draftThrows;
}

/// <summary>CharacterData フォルダを確認し、キャラクタースロット一覧表示用の名前を更新する。</summary>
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

/// <summary>指定したキャラクタースロットの一覧データを取得する。</summary>
/// <param name="slot">スロット番号。</param>
/// <returns>読み込み済みの概要。</returns>
const CustomizeCharacterSlotSummary &CustomizeCharacterEditorController::GetSlotSummary(int slot) const
{
	return slotSummaries[slot];
}

/// <summary>キャラクター draft 内の attackDataId から表示名を読み直す。</summary>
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

/// <summary>AttackPicker で選んだ技を、現在選択中のキャラクター側スロットへ割り当てる。</summary>
/// <param name="attackDataId">割り当てる AttackData ID。</param>
/// <param name="attackData">表示名確認用に読み込み済みの AttackData。</param>
void CustomizeCharacterEditorController::AssignAttackToCurrentSlot(const std::string &attackDataId,
																   const AttackData &attackData)
{
	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &drafts =
		GetAttackSlotDrafts(pickingSlotGroup);
	CustomizeCharacterAttackSlotDraft &draft = drafts[pickingSlotIndex];
	draft.attackDataId = attackDataId;
	draft.attackDisplayName = attackData.displayName.empty() ? attackDataId : attackData.displayName;
}

/// <summary>AttackData が選択中のキャラクター側スロットへ割り当て可能か確認する。</summary>
/// <param name="group">割り当て先のキャラクター側スロットグループ。</param>
/// <param name="attackData">確認する AttackData。</param>
/// <returns>通常/必殺、地上/空中の条件を満たす場合は true。</returns>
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
/// <summary>指定グループのキャラクター側スロット draft 配列を取得する。</summary>
/// <param name="group">取得するスロットグループ。</param>
/// <returns>変更可能な draft 配列。</returns>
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
/// <summary>指定グループのキャラクター側スロット draft 配列を読み取り専用で取得する。</summary>
/// <param name="group">取得するスロットグループ。</param>
/// <returns>読み取り専用の draft 配列。</returns>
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

/// <summary>編集中のキャラクターパラメータを取得する。</summary>
/// <returns>読み取り専用の CharacterParameterData。</returns>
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

/// <summary>AttackPicker の割り当て先スロットグループを設定する。</summary>
/// <param name="group">割り当て先グループ。</param>
void CustomizeCharacterEditorController::SetPickingSlotGroup(CustomizeCharacterAttackSlotGroup group)
{
	pickingSlotGroup = group;
}

/// <summary>AttackPicker の割り当て先スロット番号を設定する。</summary>
/// <param name="slotIndex">割り当て先スロット番号。</param>
void CustomizeCharacterEditorController::SetPickingSlotIndex(int slotIndex)
{
	pickingSlotIndex = std::clamp(slotIndex, 0, AttackButtonSlotCount - 1);
}

/// <summary>AttackPicker の割り当て先スロットグループを取得する。</summary>
/// <returns>割り当て先グループ。</returns>
CustomizeCharacterAttackSlotGroup CustomizeCharacterEditorController::GetPickingSlotGroup() const
{
	return pickingSlotGroup;
}

/// <summary>AttackPicker の割り当て先スロット番号を取得する。</summary>
/// <returns>割り当て先スロット番号。</returns>
int CustomizeCharacterEditorController::GetPickingSlotIndex() const
{
	return pickingSlotIndex;
}

/// <summary>キャラクター側の固定ボタンスロットを初期化する。</summary>
/// <param name="group">地上通常技、空中通常技、必殺技のどれか。</param>
/// <param name="slotIndex">ABXY の何番目か。</param>
/// <returns>未割り当て状態のスロット draft。</returns>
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

/// <summary>キャラクター draft から保存用 CharacterAttackSlotData 配列を作る。</summary>
/// <returns>AttackList.json に保存する技スロット情報。</returns>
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

/// <summary>地上通常技と空中通常技の必須スロットが埋まっているか確認する。</summary>
/// <param name="outMissingSlotName">未設定スロットがある場合の表示名。</param>
/// <returns>必須スロットが全て埋まっている場合は true。</returns>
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

/// <summary>draftParameter のキャラクター名を編集用固定バッファへコピーする。</summary>
void CustomizeCharacterEditorController::CopyCharacterNameToBuffer()
{
	characterNameBuffer.fill('\0');
	std::snprintf(characterNameBuffer.data(), characterNameBuffer.size(), "%s", draftParameter.characterName.c_str());
}
