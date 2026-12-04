#pragma once

#include "Customize/CustomizeTypes.h"
#include "Data/CharacterData.h"
#include "Data/ThrowData.h"
#include "Data/BattleSetupData.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

/// <summary>CharacterData の下書き、技の割り当て、保存と読み込みを管理する。</summary>
class CustomizeCharacterEditorController
{
  public:
	static constexpr int CharacterSlotCount = BattleSetup::CharacterSlotCount;
	const CustomizeCharacterSlotSummary &GetSlotSummary(int slot) const;
	static constexpr int AttackButtonSlotCount = 4;
	static constexpr int CharacterNameBufferSize = 128;


	const std::vector<AttackData> &GetAttackPickerItems() const;
	const AttackData *FindAttack(const std::string &id) const;
	void AssignAttackToCurrentSlot(const std::string &attackDataId, const AttackData &attackData);

	std::string BuildCharacterId(int slotIndex) const;

	std::string BuildCharacterFolderPath(int slotIndex) const;


	std::string SelectSlot(int slotIndex);
	void PrepareAttackPicker();
	const std::array<std::string, ThrowSlotCount>& GetThrowNames(bool back) const;
	void AssignThrow(bool back, const std::string& id);
	const CharacterThrowSlots& GetThrowSlots() const;

	std::string SaveDraft();

	void RefreshSlotSummaries();

	bool IsAttackCompatibleWithSlotGroup(CustomizeCharacterAttackSlotGroup group, const AttackData &attackData) const;

	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &GetAttackSlotDrafts(
		CustomizeCharacterAttackSlotGroup group);

	const std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &GetAttackSlotDrafts(
		CustomizeCharacterAttackSlotGroup group) const;

	const CharacterParameterData &GetDraftParameter() const;

	std::array<char, CharacterNameBufferSize> &GetCharacterNameBuffer();

	void SetPickingSlotGroup(CustomizeCharacterAttackSlotGroup group);

	void SetPickingSlotIndex(int slotIndex);

	CustomizeCharacterAttackSlotGroup GetPickingSlotGroup() const;

	int GetPickingSlotIndex() const;

  private:
	CustomizeCharacterAttackSlotDraft CreateAttackSlotDraft(CustomizeCharacterAttackSlotGroup group,
															int slotIndex) const;

	std::vector<CharacterAttackSlotData> BuildAttackSlotsForSave() const;

	bool AreRequiredAttackSlotsFilled(std::string &outMissingSlotName) const;

	void CopyCharacterNameToBuffer();

	void RefreshAttackSlotNames();


	CharacterParameterData draftParameter;
	/// <summary>保存前の前後の投げ割り当て。</summary>
	CharacterThrowSlots draftThrows;
	/// <summary>新規作成用の設定を読み込めなかった場合はtrue。</summary>
	bool defaultLoadFailed = false;
	std::array<char, CharacterNameBufferSize> characterNameBuffer = {};
	std::array<CustomizeCharacterSlotSummary, CharacterSlotCount> slotSummaries = {};
	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> groundAttackSlotDrafts = {};
	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> airAttackSlotDrafts = {};
	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> specialAttackSlotDrafts = {};
	CustomizeCharacterAttackSlotGroup pickingSlotGroup = CustomizeCharacterAttackSlotGroup::Ground;
	int selectedSlotIndex = 0;
	int pickingSlotIndex = 0;
	std::string editingFolderPath;
	std::vector<AttackData> attackPickerItems;
	/// <summary>前後別に、選択候補として表示する保存済み投げの名前。</summary>
	std::array<std::array<std::string, ThrowSlotCount>, 2> throwNames;
};
