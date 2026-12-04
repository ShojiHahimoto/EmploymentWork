#pragma once

#include "Customize/CustomizeTypes.h"
#include "Data/AttackData.h"
#include <optional>

#include <array>
#include <string>

enum class CustomizeAttackEditorAction
{
	None,
	OpenMotionEditor,
	OpenAttackEditor,
	Save,
	Undo,
	Redo,
	Back
};

/// <summary>
/// 編集画面が一時的に扱う技データと、硬直差入力値のスナップショット。
/// </summary>
struct AttackEditState
{
	std::optional<int> throwTechFrames; // 共通投げを編集中の場合だけ保持する。
	AttackData attackData;		 // 表示側が編集する技パラメータのコピー。
	int hitFrameAdvantage = 0;	 // 実行時スタン値ではなく編集UIの硬直差入力値。
	int guardFrameAdvantage = 0; // 実行時スタン値ではなく編集UIの硬直差入力値。
};

/// <summary>
/// カスタマイズ画面の AttackData 下書き、保存、スロット概要を管理する。
/// </summary>
class CustomizeAttackEditorController
{
  public:
	static constexpr int MaxAttackSlotCount = 40;
	static constexpr int GroundAttackSlotCount = MaxAttackSlotCount;
	static constexpr int AirAttackSlotCount = MaxAttackSlotCount;
	static constexpr int SpecialAttackSlotCount = MaxAttackSlotCount;
	const CustomizeAttackSlotSummary &GetSlotSummary(CustomizeAttackCategory category, int slot) const;
	static constexpr int AttackNameBufferSize = 128;
	static constexpr int MotionDataIdBufferSize = 128;

	std::string SelectSlot(CustomizeAttackCategory category, int slotIndex, bool commonThrow = false);

	std::string SaveDraft();
	bool HasDraftLoadFailed() const;

	AttackEditState GetEditState() const;
	void ApplyEditState(const AttackEditState &editState);
	CustomizeAttackEditorAction RequestOpenMotionEditor();
	CustomizeAttackEditorAction RequestBack() const;

	void SyncDraftFromEditor();

	void EnsureDraftMotionDataId();

	void RefreshSlotSummaries(CustomizeAttackCategory category);


	std::string BuildAttackDataId(CustomizeAttackCategory category, int slotIndex) const;

	std::string BuildMotionDataId(CustomizeAttackCategory category, int slotIndex) const;

	int GetSlotCount(CustomizeAttackCategory category) const;

	void PrepareCommonMotionPreview(const std::string &motionDataId);

	AttackData &GetDraft();

	const AttackData &GetDraft() const;

	const std::string &GetEditingAttackDataId() const;

	CustomizeAttackCategory GetSelectedCategory() const;

	int GetSelectedSlotIndex() const;

	std::array<char, AttackNameBufferSize> &GetDisplayNameBuffer();

	std::array<char, MotionDataIdBufferSize> &GetMotionDataIdBuffer();

	const std::array<char, MotionDataIdBufferSize> &GetMotionDataIdBuffer() const;

  private:
	bool LoadDefaultAttackData(CustomizeAttackCategory category, int slotIndex, AttackData& attackData) const;

	void CopyDisplayNameToBuffer();

	void CopyMotionDataIdToBuffer();

	void FromStunFramesToFrameAdvantage();

	void FromFrameAdvantageToStunFrames();
	void NormalizeDraftForSelectedCategory();

	AttackEditState state;
	/// <summary>技の保存済みデータか初期設定の読み込みに失敗した場合はtrue。</summary>
	bool draftLoadFailed = false;
	std::array<char, AttackNameBufferSize> displayNameBuffer = {};
	std::array<char, MotionDataIdBufferSize> motionDataIdBuffer = {};
	std::string editingAttackDataId;
	CustomizeAttackCategory selectedCategory = CustomizeAttackCategory::Ground;
	int selectedSlotIndex = 0;
	std::array<std::array<CustomizeAttackSlotSummary, MaxAttackSlotCount>, 3> slotSummaries = {};
};
