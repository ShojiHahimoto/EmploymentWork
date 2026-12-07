#include "Controller/CustomizeAttackEditorController.h"

#include "Data/AttackDataSaver.h"
#include "Data/ThrowData.h"
#include "Data/CharacterDataLoader.h"
#include "Data/MotionDataLoader.h"
#include <SimpleMath.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <vector>

using namespace DirectX::SimpleMath;

namespace
{
constexpr const char *AttackDataRootPath = "assets/AttackData";
constexpr const char *CategoryLabels[] = {"Ground", "Air", "Special"};
/// <summary>
/// CustomizeAttackCategory を配列アクセス用の番号へ変換する。
/// </summary>
/// <param name="category">変換するカテゴリ。</param>
/// <returns>Ground=0、Air=1、Special=2 の番号。</returns>
int ToCategoryIndex(CustomizeAttackCategory category)
{
	return static_cast<int>(category);
}

/// <summary>
/// 編集対象の AttackData ID から JSON ファイルのパスを作る。
/// </summary>
/// <param name="attackDataId">assets/AttackData から見た拡張子なしの技 ID。</param>
/// <returns>読み書き対象の JSON ファイルパス。</returns>
std::filesystem::path BuildAttackDataPath(const std::string &attackDataId)
{
	return std::filesystem::path(AttackDataRootPath) / (attackDataId + ".json");
}

/// <summary>
/// MotionData ID が攻撃モーション用の保存領域を指しているか確認する。
/// </summary>
/// <param name="motionDataId">確認する MotionData ID。</param>
/// <returns>Attack/ から始まる場合は true。</returns>
bool IsAttackMotionDataId(const std::string &motionDataId)
{
	return motionDataId.rfind("Attack/", 0) == 0;
}

/// <summary>
/// 通常技カテゴリから固定の発動可能状態を取得する。
/// </summary>
/// <param name="category">通常技カテゴリ。</param>
/// <returns>地上技なら Ground、空中技なら Air。</returns>
AttackUsableState GetFixedNormalUsableState(CustomizeAttackCategory category)
{
	return category == CustomizeAttackCategory::Air ? AttackUsableState::Air : AttackUsableState::Ground;
}

/// <summary>
/// 編集値が負数や総フレーム外にならないよう補正する。
/// </summary>
/// <param name="attackData">補正する AttackData。</param>
void ClampAttackDataValues(AttackData &attackData)
{
	attackData.damage = std::max(0, attackData.damage);
	attackData.hitstunFrames = std::max(0, attackData.hitstunFrames);
	attackData.guardstunFrames = std::max(0, attackData.guardstunFrames);

	attackData.frame.startup = std::max(2, attackData.frame.startup);
	attackData.frame.active = std::max(0, attackData.frame.active);
	attackData.frame.recovery = std::max(0, attackData.frame.recovery);

	if (attackData.usableState != AttackUsableState::Air)
	{
		attackData.usableState = AttackUsableState::Ground;
	}

	if (attackData.usableState == AttackUsableState::Air)
	{
		attackData.hitReactionType = HitReactionType::Normal;
	}

	if (attackData.attackHeight == AttackHeight::Unknown)
	{
		attackData.attackHeight = AttackHeight::High;
	}

	for (AttackHitboxData &hitbox : attackData.hitboxes)
	{
		hitbox.size.x = std::max(0.0f, hitbox.size.x);
		hitbox.size.y = std::max(0.0f, hitbox.size.y);
	}

	const int totalFrames = GetAttackTotalFrames(attackData.frame);
	const int maxActionFrame = totalFrames - 1;

	for (AttackMovementKeyData &movementKey : attackData.movementKeys)
	{
		movementKey.frame = std::clamp(movementKey.frame, 0, maxActionFrame);
	}

	std::sort(attackData.movementKeys.begin(), attackData.movementKeys.end(),
			  [](const AttackMovementKeyData &left, const AttackMovementKeyData &right)
			  {
				  return left.frame < right.frame;
			  });

	attackData.cancelSetting.startFrame = std::max(0, attackData.cancelSetting.startFrame);
	attackData.cancelSetting.startFrame = std::min(attackData.cancelSetting.startFrame, maxActionFrame);
	attackData.cancelSetting.endFrame =
		std::max(attackData.cancelSetting.startFrame, attackData.cancelSetting.endFrame);
	attackData.cancelSetting.endFrame = std::min(attackData.cancelSetting.endFrame, maxActionFrame);

	attackData.cancelSetting.cancelTypes.erase(std::remove(attackData.cancelSetting.cancelTypes.begin(),
														   attackData.cancelSetting.cancelTypes.end(),
														   AttackCancelType::Unknown),
											   attackData.cancelSetting.cancelTypes.end());
}
} // namespace

std::string CustomizeAttackEditorController::SelectSlot(CustomizeAttackCategory category, int slotIndex, bool commonThrow)
{
	draftLoadFailed = false;
	selectedCategory = category;
	selectedSlotIndex = slotIndex;
	editingAttackDataId = commonThrow ? ThrowData::CommonId : BuildAttackDataId(category, slotIndex);

	state.throwTechFrames.reset();
	if (commonThrow)
	{
		ThrowData data;
		const bool loaded = LoadCommonThrowData(data);
		state.attackData = {};
		state.attackData.attackDataId = editingAttackDataId;
		state.attackData.displayName = loaded ? data.displayName : "Common Throw";
		state.attackData.motionDataId = data.motionDataId;
		state.attackData.damage = data.damage;
		state.attackData.frame = data.frame;
		state.attackData.hitboxes = std::move(data.hitboxes);
		state.attackData.movementKeys = std::move(data.movementKeys);
		state.throwTechFrames = data.throwTechFrames;
		if (state.attackData.hitboxes.empty())
		{
			state.attackData.hitboxes.emplace_back();
		}

		ClampAttackDataValues(state.attackData);
		FromStunFramesToFrameAdvantage();
		CopyDisplayNameToBuffer();
		CopyMotionDataIdToBuffer();
		return loaded ? "Loaded common throw data." : "New common throw draft.";
	}

	std::string statusMessage;
	const bool hasSavedData = std::filesystem::exists(BuildAttackDataPath(editingAttackDataId));

	if (!hasSavedData)
	{
		state.attackData = {};
		if (!LoadDefaultAttackData(category, slotIndex, state.attackData))
		{
			draftLoadFailed = true;
			return "技の初期設定を読み込めませんでした。";
		}
		statusMessage = "New draft created.";
	}
	else
	{
		if (!CharacterDataLoader::LoadAttackData(editingAttackDataId, state.attackData))
		{
			draftLoadFailed = true;
			return "保存済みの技を読み込めませんでした。";
		}
		state.attackData.attackDataId = editingAttackDataId;
		statusMessage = "Loaded existing attack data.";
	}

	if (state.attackData.hitboxes.empty())
	{
		state.attackData.hitboxes.push_back(AttackHitboxData{});
	}

	state.attackData.attackKind = category == CustomizeAttackCategory::Special ? AttackKind::Special : AttackKind::Normal;

	if (category == CustomizeAttackCategory::Special)
	{
		if (state.attackData.usableState != AttackUsableState::Air)
		{
			state.attackData.usableState = AttackUsableState::Ground;
		}
	}
	else
	{
		state.attackData.commandId = AttackCommandId::None;
		state.attackData.usableState = GetFixedNormalUsableState(category);
	}

	if (state.attackData.usableState == AttackUsableState::Air)
	{
		state.attackData.hitReactionType = HitReactionType::Normal;
	}

	ClampAttackDataValues(state.attackData);
	FromStunFramesToFrameAdvantage();

	CopyDisplayNameToBuffer();
	CopyMotionDataIdToBuffer();

	return statusMessage;
}

std::string CustomizeAttackEditorController::SaveDraft()
{
	if (draftLoadFailed)
	{
		return "技のデータを読み込めなかったため保存できません。";
	}

	SyncDraftFromEditor();

	if (state.throwTechFrames)
	{
		const auto& fields = state.attackData;
		ThrowData data;
		LoadCommonThrowData(data);
		data.displayName = fields.displayName;
		data.motionDataId = fields.motionDataId;
		data.damage = fields.damage;
		data.throwTechFrames = *state.throwTechFrames;
		data.frame = fields.frame;
		data.hitboxes = fields.hitboxes;
		data.movementKeys = fields.movementKeys;

		return SaveCommonThrowData(data) ? "Saved: assets/AttackData/Throw/Common.json" : "Save failed.";
	}

	if (AttackDataSaver::SaveAttackData(editingAttackDataId, state.attackData))
	{

		return "Saved: assets/AttackData/" + editingAttackDataId + ".json";
	}

	return "Save failed.";
}

AttackEditState CustomizeAttackEditorController::GetEditState() const
{
	return state;
}

void CustomizeAttackEditorController::ApplyEditState(const AttackEditState &editState)
{
	state = editState;
	state.attackData.attackDataId = editingAttackDataId;
	NormalizeDraftForSelectedCategory();

	CopyDisplayNameToBuffer();
	CopyMotionDataIdToBuffer();
}

CustomizeAttackEditorAction CustomizeAttackEditorController::RequestOpenMotionEditor()
{
	EnsureDraftMotionDataId();

	return CustomizeAttackEditorAction::OpenMotionEditor;
}

CustomizeAttackEditorAction CustomizeAttackEditorController::RequestBack() const
{
	return CustomizeAttackEditorAction::Back;
}

void CustomizeAttackEditorController::SyncDraftFromEditor()
{
	state.attackData.attackDataId = editingAttackDataId;
	state.attackData.displayName = displayNameBuffer.data();
	state.attackData.motionDataId = motionDataIdBuffer.data();
	EnsureDraftMotionDataId();
	NormalizeDraftForSelectedCategory();
}

void CustomizeAttackEditorController::NormalizeDraftForSelectedCategory()
{
	// 編集画面の硬直差を、対戦中に使うヒット・ガード硬直へ変換する。
	FromFrameAdvantageToStunFrames();

	state.attackData.attackKind =
		selectedCategory == CustomizeAttackCategory::Special ? AttackKind::Special : AttackKind::Normal;

	// 必殺技は地上・空中の選択を維持し、通常技はカテゴリで固定してコマンドを外す。
	if (selectedCategory == CustomizeAttackCategory::Special)
	{
		if (state.attackData.usableState != AttackUsableState::Air)
		{
			state.attackData.usableState = AttackUsableState::Ground;
		}
	}
	else
	{
		state.attackData.commandId = AttackCommandId::None;
		state.attackData.usableState = GetFixedNormalUsableState(selectedCategory);
	}

	// 空中技の被弾反応は通常に揃え、最後に値の範囲を補正する。
	if (state.attackData.usableState == AttackUsableState::Air)
	{
		state.attackData.hitReactionType = HitReactionType::Normal;
	}

	ClampAttackDataValues(state.attackData);
}

void CustomizeAttackEditorController::FromStunFramesToFrameAdvantage()
{
	state.hitFrameAdvantage = ConvertStunFramesToFrameAdvantage(state.attackData.frame, state.attackData.hitstunFrames);
	state.guardFrameAdvantage = ConvertStunFramesToFrameAdvantage(state.attackData.frame, state.attackData.guardstunFrames);
}

void CustomizeAttackEditorController::FromFrameAdvantageToStunFrames()
{
	state.attackData.hitstunFrames = ConvertFrameAdvantageToStunFrames(state.attackData.frame, state.hitFrameAdvantage);
	state.attackData.guardstunFrames = ConvertFrameAdvantageToStunFrames(state.attackData.frame, state.guardFrameAdvantage);
}

void CustomizeAttackEditorController::EnsureDraftMotionDataId()
{
	const std::string expectedMotionDataId = state.throwTechFrames.has_value()
		? ThrowData::CommonMotionId : BuildMotionDataId(selectedCategory, selectedSlotIndex);

	if (state.attackData.motionDataId.empty() || state.attackData.motionDataId == "debug_right_arm_wave" ||
		state.attackData.motionDataId == BuildAttackDataId(selectedCategory, selectedSlotIndex) ||
		!IsAttackMotionDataId(state.attackData.motionDataId) || state.attackData.motionDataId != expectedMotionDataId)
	{
		state.attackData.motionDataId = expectedMotionDataId;
	}

	CopyMotionDataIdToBuffer();
}

void CustomizeAttackEditorController::RefreshSlotSummaries(CustomizeAttackCategory category)
{
	const int categoryIndex = ToCategoryIndex(category);
	const int slotCount = GetSlotCount(category);
	std::array<CustomizeAttackSlotSummary, MaxAttackSlotCount> &summaries = slotSummaries[categoryIndex];

	for (int slotIndex = 0; slotIndex < MaxAttackSlotCount; ++slotIndex)
	{
		CustomizeAttackSlotSummary &summary = summaries[slotIndex];
		summary = CustomizeAttackSlotSummary{};

		if (slotIndex >= slotCount)
		{
			continue;
		}

		const std::string attackDataId = BuildAttackDataId(category, slotIndex);

		if (!std::filesystem::exists(BuildAttackDataPath(attackDataId)))
		{
			continue;
		}

		AttackData loadedAttack;

		if (!CharacterDataLoader::LoadAttackData(attackDataId, loadedAttack))
		{
			summary.hasSavedData = true;
			summary.displayName = attackDataId;

			continue;
		}

		summary.hasSavedData = true;
		summary.frame = loadedAttack.frame;
		summary.displayName = loadedAttack.displayName.empty() ? attackDataId : loadedAttack.displayName;
	}
}

const CustomizeAttackSlotSummary &CustomizeAttackEditorController::GetSlotSummary(
	CustomizeAttackCategory category, int slot) const
{
	return slotSummaries[ToCategoryIndex(category)][slot];
}


std::string CustomizeAttackEditorController::BuildAttackDataId(CustomizeAttackCategory category, int slotIndex) const
{
	std::ostringstream stream;
	stream << CategoryLabels[ToCategoryIndex(category)] << "/slot_";
	stream << std::setw(2) << std::setfill('0') << slotIndex;

	return stream.str();
}

std::string CustomizeAttackEditorController::BuildMotionDataId(CustomizeAttackCategory category, int slotIndex) const
{
	std::ostringstream stream;
	stream << "Attack/" << CategoryLabels[ToCategoryIndex(category)] << "/slot_";
	stream << std::setw(2) << std::setfill('0') << slotIndex;

	return stream.str();
}

int CustomizeAttackEditorController::GetSlotCount(CustomizeAttackCategory category) const
{
	switch (category)
	{
	case CustomizeAttackCategory::Air:
		return AirAttackSlotCount;
	case CustomizeAttackCategory::Special:
		return SpecialAttackSlotCount;
	case CustomizeAttackCategory::Ground:
	default:
		return GroundAttackSlotCount;
	}
}

void CustomizeAttackEditorController::PrepareCommonMotionPreview(const std::string &motionDataId)
{
	state.attackData = AttackData();
	state.attackData.frame.startup = 2;
	state.attackData.frame.active = 1;
	state.attackData.frame.recovery = 27;
	state.attackData.motionDataId = motionDataId;

	FromStunFramesToFrameAdvantage();

	editingAttackDataId.clear();
	motionDataIdBuffer.fill('\0');
	std::snprintf(motionDataIdBuffer.data(), motionDataIdBuffer.size(), "%s", motionDataId.c_str());
}

AttackData &CustomizeAttackEditorController::GetDraft()
{
	return state.attackData;
}

const AttackData &CustomizeAttackEditorController::GetDraft() const
{
	return state.attackData;
}

const std::string &CustomizeAttackEditorController::GetEditingAttackDataId() const
{
	return editingAttackDataId;
}

CustomizeAttackCategory CustomizeAttackEditorController::GetSelectedCategory() const
{
	return selectedCategory;
}

int CustomizeAttackEditorController::GetSelectedSlotIndex() const
{
	return selectedSlotIndex;
}

/// <summary>表示名入力用バッファを取得する。</summary>
/// <returns>ImGui InputText に渡す固定長バッファ。</returns>
std::array<char, CustomizeAttackEditorController::AttackNameBufferSize> &CustomizeAttackEditorController::
	GetDisplayNameBuffer()
{
	return displayNameBuffer;
}

/// <summary>MotionData ID 入力用バッファを取得する。</summary>
/// <returns>ImGui 表示に使う固定長バッファ。</returns>
std::array<char, CustomizeAttackEditorController::MotionDataIdBufferSize> &CustomizeAttackEditorController::
	GetMotionDataIdBuffer()
{
	return motionDataIdBuffer;
}

/// <summary>MotionData ID 入力用バッファを取得する。</summary>
/// <returns>読み取り専用の固定長バッファ。</returns>
const std::array<char, CustomizeAttackEditorController::MotionDataIdBufferSize> &CustomizeAttackEditorController::
	GetMotionDataIdBuffer() const
{
	return motionDataIdBuffer;
}

bool CustomizeAttackEditorController::LoadDefaultAttackData(CustomizeAttackCategory category, int slotIndex,
	AttackData& attackData) const
{
	const std::string path = std::string("assets/DefaultSettings/Attack/")
		+ CategoryLabels[ToCategoryIndex(category)] + ".json";
	if (!CharacterDataLoader::LoadAttackData(path, attackData))
	{
		return false;
	}

	// テンプレートの値を使い、保存先に対応するIDだけを設定する。
	attackData.attackDataId = editingAttackDataId;
	attackData.motionDataId = BuildMotionDataId(category, slotIndex);
	return true;
}

bool CustomizeAttackEditorController::HasDraftLoadFailed() const
{
	return draftLoadFailed;
}

void CustomizeAttackEditorController::CopyDisplayNameToBuffer()
{
	displayNameBuffer.fill('\0');
	std::snprintf(displayNameBuffer.data(), displayNameBuffer.size(), "%s", state.attackData.displayName.c_str());
}

void CustomizeAttackEditorController::CopyMotionDataIdToBuffer()
{
	motionDataIdBuffer.fill('\0');
	std::snprintf(motionDataIdBuffer.data(), motionDataIdBuffer.size(), "%s", state.attackData.motionDataId.c_str());
}
