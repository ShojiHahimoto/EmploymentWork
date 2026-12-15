#include "Controller/CustomizeAttackFlowController.h"
#include "Customize/AttackResourceRules.h"

#pragma execution_character_set("utf-8")
#include "Input/InputSystem.h"
#include "Input/InputTypes.h"
#include "Manager/SceneManager.h"
#include "Manager/LoadWorker.h"
#include "Manager/SaveWorker.h"
#include "Scene/CustomizeSelectScene.h"
#include "Data/ThrowData.h"
#include "ThirdParty/imgui-docking/imgui.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <utility>

using namespace DirectX::SimpleMath;

namespace
{
/// <summary>UI操作の区切りだけに使う単調増加時刻を返す。</summary>
/// <returns>秒単位の時刻。ゲームのΔTimeや進行フレームには使用しない。</returns>
double EditHistoryTime()
{
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
} // namespace

CustomizeAttackFlowController::CustomizeAttackFlowController(int initialWidth, int initialHeight,
	CustomizeAttackTarget target)
	: target(std::move(target)), width(initialWidth), height(initialHeight)
{
}

void CustomizeAttackFlowController::Enter(LoadWorker *worker, SaveWorker *writer)
{
	Input::InputSystem::SetActionMap(Input::InputActionMapId::UI);
	editorUI.SetWorkers(worker, writer);
	saveWorker = writer;
	previewController.Initialize();
}

PreparedAttackDraft CustomizeAttackFlowController::PrepareDraft(const CustomizeAttackTarget &target)
{
	PreparedAttackDraft prepared;

	if (const auto *slot = std::get_if<CustomizeAttackSlot>(&target))
	{
		const auto status = prepared.attack.SelectSlot(slot->category, slot->index, slot->commonThrow);
		if (prepared.attack.HasDraftLoadFailed())
		{
			prepared.status = status;
			return prepared;
		}
		const std::string oldId = prepared.attack.GetDraft().motionDataId;
		prepared.attack.EnsureDraftMotionDataId();

		const auto &attack = prepared.attack.GetDraft();
		const std::string legacy = oldId.starts_with("Attack/") ? oldId : std::string{};
		prepared.status = prepared.motion.LoadDraft(attack.motionDataId, attack.motionDataId,
													GetAttackTotalFrames(attack.frame),
													CustomizeMotionEditorController::DraftKind::Attack, legacy);
	}
	else
	{
		const auto &common = std::get<CustomizeCommonMotionSlot>(target);
		if (common.name.starts_with("Throw/"))
		{
			ThrowSlotData data;
			LoadThrowSlot(common.name, data);
			prepared.commonMotionId = common.name;
			prepared.throwName = data.displayName;
			prepared.throwDamageFrame = data.damageFrame;

			// 同じ枠の投げ側と被投げ側を一緒に開く。
			const auto attackerId = BuildThrowMotionId(common.name, false);
			const auto defenderId = BuildThrowMotionId(common.name, true);
			prepared.attack.PrepareCommonMotionPreview(attackerId);
			prepared.partnerAttack.PrepareCommonMotionPreview(defenderId);
			prepared.status = prepared.motion.LoadDraft(attackerId, "投げ側", 30,
				CustomizeMotionEditorController::DraftKind::Throw);
			prepared.partnerMotion.LoadDraft(defenderId, "被投げ側", 30,
				CustomizeMotionEditorController::DraftKind::Throw);
			// 描画キーにはZだけ残し、XYは実移動トラックから読む。
			for (auto* editor : {&prepared.motion, &prepared.partnerMotion})
			{
				for (auto& key : editor->GetDraft().rootOffsetKeys)
				{
					key.offset.x = 0.0f;
					key.offset.y = 0.0f;
				}
			}
			prepared.attack.GetDraft().movementKeys = std::move(data.attackerMovement);
			prepared.partnerAttack.GetDraft().movementKeys = std::move(data.defenderMovement);
			return prepared;
		}
		prepared.commonMotionId = "Common/" + common.name;
		prepared.attack.PrepareCommonMotionPreview(prepared.commonMotionId);
		prepared.status = prepared.motion.LoadDraft(prepared.commonMotionId, common.name, 30,
			common.name.starts_with("Throw") ? CustomizeMotionEditorController::DraftKind::Throw
				: CustomizeMotionEditorController::DraftKind::Common);
	}

	return prepared;
}

void CustomizeAttackFlowController::ApplyPreparedDraft(PreparedAttackDraft &&prepared)
{
	attackEditor = std::move(prepared.attack);
	motionEditor = std::move(prepared.motion);
	statusMessage = std::move(prepared.status);
	editingCommonMotionId = std::move(prepared.commonMotionId);

	editingThrowPair = editingCommonMotionId.starts_with("Throw/");
	editingCommonMotion = !editingThrowPair && !editingCommonMotionId.empty();
	mode = editingCommonMotion || editingThrowPair ? CustomizeMode::MotionEditor : CustomizeMode::AttackEditor;
	if (editingThrowPair)
	{
		partnerMotionEditor = std::move(prepared.partnerMotion);
		std::snprintf(throwName.data(), throwName.size(), "%s", prepared.throwName.c_str());
		partnerAttackEditor = std::move(prepared.partnerAttack);
		throwLengths = {motionEditor.GetDraft().totalFrames, partnerMotionEditor.GetDraft().totalFrames};

		// 旧データは両役が拘束される最終フレームを表示する。
		const int lastFrame = std::max(1, std::min(throwLengths[0], throwLengths[1]));
		throwDamageFrame = prepared.throwDamageFrame < 0 ? lastFrame : std::min(prepared.throwDamageFrame + 1, lastFrame);
		UpdateThrowTimeline();
	}
}

const CustomizeAttackTarget &CustomizeAttackFlowController::GetTarget() const
{
	return target;
}

void CustomizeAttackFlowController::Exit()
{
	previewController.Release();
}

void CustomizeAttackFlowController::Update()
{
	ApplySaveResult();
	if (editingThrowPair)
	{
		if (swapThrowRole && !pendingSave.valid() && !previewController.IsGizmoEditing())
		{
			swapThrowRole = false;
			editingDefender = !editingDefender;
			previewController.Stop();
			// 編集する役の下書きと履歴に切り替える。
			std::swap(attackEditor, partnerAttackEditor);
			std::swap(motionEditor, partnerMotionEditor);
			editHistory.Commit();
			std::swap(editHistory, partnerEditHistory);
		}
		UpdateThrowTimeline();
	}
	UpdatePreviewPlayback();
	UpdateAttackEditorControls();
}

void CustomizeAttackFlowController::UpdateThrowTimeline()
{
	const int role = editingDefender ? 1 : 0;
	motionEditor.GetDraft().totalFrames = throwLengths[role];
	partnerMotionEditor.GetDraft().totalFrames = throwLengths[1 - role];
	const int total = std::max(1, std::max(throwLengths[0], throwLengths[1]));
	for (auto* editor : {&attackEditor, &partnerAttackEditor})
	{
		editor->GetDraft().frame = {2, 0, total - 1};
	}
}

void CustomizeAttackFlowController::SetThrowPreviewTexture(ID3D11ShaderResourceView* texture)
{
	previewController.throwGoldTexture = texture;
}

void CustomizeAttackFlowController::DrawBackdrop(Renderer &renderer)
{
	editorUI.DrawBackdrop(renderer, width, height);
}

void CustomizeAttackFlowController::DrawPreview(Renderer &renderer)
{
	EnsureDraftAttackMotionDataId();

	ClampPreviewCurrentFrame();

	previewController.throwPartnerMotion = editingThrowPair ? &partnerMotionEditor.GetDraft() : nullptr;
	previewController.throwPartnerKeys = editingThrowPair ? &partnerAttackEditor.GetDraft().movementKeys : nullptr;
	previewController.throwPartnerLength = editingThrowPair ? throwLengths[editingDefender ? 0 : 1] : 0;
	const RECT region = CustomizeEditorUI::PreviewRegion(width, height);
	RenderAttackPreview(renderer, &region);
}

void CustomizeAttackFlowController::DrawInterface(Renderer &renderer)
{
	editorUI.Draw(renderer);
#if defined(_DEBUG)
	if (editingThrowPair)
	{
		if (ImGui::Begin("投げモーション"))
		{
			const bool saving = pendingSave.valid();
			ImGui::BeginDisabled(saving);
			ImGui::InputText("投げ名", throwName.data(), throwName.size());
			if (ImGui::Button(editingDefender ? "投げ側を編集" : "被投げ側を編集"))
			{
				swapThrowRole = true;
			}
			ImGui::InputInt("投げ側の長さ", &throwLengths[0]);
			ImGui::InputInt("被投げ側の長さ", &throwLengths[1]);
			for (int& length : throwLengths)
			{
				length = std::clamp(length, 2, 100000);
			}
			// 両役が再生中の範囲にダメージ発生Fを収める。
			ImGui::InputInt("ダメージ発生F", &throwDamageFrame);
			throwDamageFrame = std::clamp(throwDamageFrame, 1, std::min(throwLengths[0], throwLengths[1]));

			if (ImGui::Button("二体分を保存"))
			{
				SaveDraftMotion();
			}
			ImGui::EndDisabled();
		}
		ImGui::End();
	}
#endif
}

void CustomizeAttackFlowController::OnResize(int newWidth, int newHeight)
{
	if (newWidth <= 0 || newHeight <= 0)
	{
		return;
	}

	width = newWidth;
	height = newHeight;
}

void CustomizeAttackFlowController::NavigateBack()
{
	if (pendingSave.valid() || editorUI.IsPresetSavePending())
	{
		return;
	}

	if (const auto *slot = std::get_if<CustomizeAttackSlot>(&target))
	{
		SceneManager::GetInstance().RequestChangeScene(
			std::make_unique<CustomizeSelectScene>(width, height, slot->commonThrow ? CustomizeMode::AttackCategorySelect : CustomizeMode::AttackSlotSelect, slot->category));

		return;
	}

	SceneManager::GetInstance().RequestChangeScene(
		std::make_unique<CustomizeSelectScene>(width, height,
			editingThrowPair ? CustomizeMode::AttackCategorySelect : CustomizeMode::CommonMotionSelect));
}

void CustomizeAttackFlowController::UpdateAttackEditorControls()
{
	// 操作前の状態を保存
	motionEditor.ConfigurePoseSampling(previewController, !editingCommonMotion, attackEditor.GetDraft().usableState);

	const auto before = CaptureEditSnapshot();
	const bool gizmoWasActive = previewController.IsGizmoEditing();

	// 実際のUI操作部分
	editorUI.Update(attackEditor, previewController, width, height, statusMessage, motionEditor,
					mode == CustomizeMode::MotionEditor, editingCommonMotion, editHistory.CanUndo(),
					editHistory.CanRedo());
	const CustomizeAttackEditorAction action = editorUI.GetRequestedAction();

	// 操作前と操作後の差分を比較し、変更があれば残す
	const auto after = CaptureEditSnapshot();
	const auto interaction = editorUI.GetEditInteraction();
	const bool changed = !CustomizeEditHistory::Equal(before, after);

	// 編集中はプレビューを停止する
	if (changed || interaction.ongoing)
	{
		previewController.Stop();
	}

	// 変更があった場合履歴管理に知らせる処理
	//  現状imguizumoを描画側で処理しているため、Gizumo操作中に履歴を区切らないための条件分岐
	if (!gizmoWasActive || changed)
	{
		editHistory.Observe(before, after, interaction.id, interaction.ongoing, interaction.wheel, EditHistoryTime());
	}

	// 以下各操作ごとの処理
	if (action != CustomizeAttackEditorAction::None)
	{
		editHistory.Commit();
		previewController.CancelGizmoEditing();
	}

	if (action == CustomizeAttackEditorAction::Undo || action == CustomizeAttackEditorAction::Redo)
	{
		previewController.Stop();
		previewController.CancelGizmoEditing();

		CustomizeEditSnapshot restored;

		const bool found =
			action == CustomizeAttackEditorAction::Undo ? editHistory.Undo(restored) : editHistory.Redo(restored);

		statusMessage =
			found ? (action == CustomizeAttackEditorAction::Undo ? "操作を元に戻しました。" : "操作をやり直しました。")
				  : "対象の操作はありません。";

		if (found)
		{
			RestoreEditSnapshot(restored);
		}

		return;
	}

	if (action == CustomizeAttackEditorAction::Save)
	{
		SaveDraftMotion();

		return;
	}

	if (action == CustomizeAttackEditorAction::OpenAttackEditor)
	{
		if (editingThrowPair)
		{
			NavigateBack();
		}
		else
		{
			mode = CustomizeMode::AttackEditor;
		}

		return; // 編集画面同士の切替なので、下書きとカメラを維持する。
	}

	if (action == CustomizeAttackEditorAction::OpenMotionEditor)
	{
		mode = CustomizeMode::MotionEditor;
		ClampPreviewCurrentFrame();

		return;
	}

	if (action == CustomizeAttackEditorAction::Back)
	{
		NavigateBack();

		return;
	}

	ClampPreviewCurrentFrame();
}

void CustomizeAttackFlowController::EnsureDraftAttackMotionDataId()
{
	if (editingCommonMotion || editingThrowPair)
	{
		return;
	}

	attackEditor.EnsureDraftMotionDataId();
}

void CustomizeAttackFlowController::SaveDraftMotion()
{
	if (attackEditor.HasDraftLoadFailed())
	{
		statusMessage = "技のデータを読み込めなかったため保存できません。";
		return;
	}

	if (!saveWorker || pendingSave.valid() || !motionEditor.HasDraft())
	{
		return;
	}

	EnsureDraftAttackMotionDataId();

	if (editingThrowPair)
	{
		auto attacker = editingDefender ? partnerMotionEditor : motionEditor;
		auto defender = editingDefender ? motionEditor : partnerMotionEditor;
		const auto& attackerKeys = (editingDefender ? partnerAttackEditor : attackEditor).GetDraft().movementKeys;
		const auto& defenderKeys = (editingDefender ? attackEditor : partnerAttackEditor).GetDraft().movementKeys;
		const auto lengths = throwLengths;
		const int damageFrame = throwDamageFrame - 1;
		const std::string name = throwName.data();
		const auto slotId = editingCommonMotionId;
		if (name.empty())
		{
			statusMessage = "投げ名を入力してください。";
			return;
		}

		statusMessage = "保存中";
		pendingSave = saveWorker->Enqueue([attacker, defender, attackerKeys, defenderKeys, lengths, damageFrame, name, slotId]() mutable
		{
			// 両役のモーションが保存できてから一覧用の設定を書く。
			if (!attacker.SaveDraft(BuildThrowMotionId(slotId, false), lengths[0], false).starts_with("Saved MotionData:")
				|| !defender.SaveDraft(BuildThrowMotionId(slotId, true), lengths[1], false).starts_with("Saved MotionData:"))
			{
				return std::string("投げモーションの保存に失敗しました。");
			}

			const ThrowSlotData data{name, damageFrame, attackerKeys, defenderKeys};
			return SaveThrowSlot(slotId, data) ? std::string("二体分の投げモーションを保存しました。")
				: std::string("投げの移動キーとダメージ発生Fを保存できませんでした。");
		});
		return;
	}

	// 打撃技は両ファイルの保存を予約する前に入力範囲を確認する。
	if (!editingCommonMotion && !attackEditor.GetEditState().throwTechFrames)
	{
		const auto* rules = GetAttackEditorResourceRules();
		if (!rules)
		{
			statusMessage = "技のリソース設定を読み込めません。";
			return;
		}

		const auto edit = attackEditor.GetEditState();
		if (!IsAttackResourceInputValid(*rules, edit.attackData, edit.hitFrameAdvantage, edit.guardFrameAdvantage))
		{
			statusMessage = "設定範囲外の技パラメータがあります。";
			return;
		}

		// コマンド加算後の上限を超えた技は、下書きを保持したまま保存を中止する。
		const auto resourceCost = EvaluateAttackResource(
			*rules, edit.attackData, edit.hitFrameAdvantage, edit.guardFrameAdvantage);
		if (resourceCost.used > resourceCost.limit)
		{
			statusMessage = "総リソース超過：" + std::to_string(resourceCost.used)
				+ " / " + std::to_string(resourceCost.limit) + " pt（"
				+ std::to_string(resourceCost.used - resourceCost.limit) + " pt超過）";
			return;
		}
	}

	const std::string motionId = GetEditingMotionDataId();
	const int total = GetPreviewTotalFrames();
	const bool common = editingCommonMotion;
	const bool looping = common && motionEditor.GetDraft().looping;
	statusMessage = "保存中";
	pendingSave = saveWorker->Enqueue([motion = motionEditor, attack = attackEditor, motionId, total, common, looping]() mutable
	{
		const auto motionResult = motion.SaveDraft(motionId, total, looping);
		if (!motionResult.starts_with("Saved MotionData:"))
		{
			return motionResult;
		}

		if (!common && !attack.SaveDraft().starts_with("Saved:"))
		{
			return std::string("MotionData saved, but AttackData save failed. Retry saving both files.");
		}

		return common ? std::string("モーションを保存しました。") : std::string("技とモーションを保存しました。");
	});
}

void CustomizeAttackFlowController::ApplySaveResult()
{
	if (!pendingSave.valid() || pendingSave.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
	{
		return;
	}

	try
	{
		statusMessage = pendingSave.get();
	}
	catch (const std::exception &)
	{
		statusMessage = "保存に失敗しました。";
	}
}

void CustomizeAttackFlowController::UpdatePreviewPlayback()
{
	const bool isPreviewMode = mode == CustomizeMode::AttackEditor || mode == CustomizeMode::MotionEditor;
	const bool advanced = previewController.UpdatePlayback(
		isPreviewMode, editingCommonMotion && motionEditor.GetDraft().looping, GetPreviewTotalFrames());
	if (!advanced)
	{
		return;
	}

	const int actionFrame = GetPreviewActionFrame();

	if (actionFrame >= 0)
	{
		const AttackData &draftAttack = attackEditor.GetDraft();
		motionEditor.RefreshFrameEditValues(actionFrame);
		attackMovementKeyOffset = motionEditor.GetAttackMovementOffsetAtFrame(draftAttack, actionFrame);
	}
}

void CustomizeAttackFlowController::RenderAttackPreview(Renderer &renderer, const RECT *region)
{
	const auto beforeEdit = CaptureEditSnapshot();
	const int actionFrame = GetPreviewActionFrame();
	const bool motionMode = mode == CustomizeMode::MotionEditor;
	const bool movementMode = motionMode && editorUI.IsMovementSelected();
	previewController.rootMovementGizmoEnabled =
		movementMode && !previewController.IsPlaying() &&
		(!editingThrowPair || actionFrame < motionEditor.GetDraft().totalFrames) &&
		(editingCommonMotion ? motionEditor.HasRootOffsetKeyframe(actionFrame)
							 : motionEditor.HasAttackMovementKeyframe(attackEditor.GetDraft(), actionFrame));
	if (motionMode)
	{
		previewController.editorToolbarExclusions = editorUI.PreviewToolbarExclusions();
	}
	else
	{
		previewController.editorToolbarExclusions.clear();
	}

	previewController.editorInputBlocked = false; // プリセットはパネル内展開なのでプレビュー全体を遮断しない。
	previewController.showJointMarkers = editorUI.AreMarkersVisible();
	previewController.showGhost = editorUI.IsGhostVisible();
	previewController.selectedMarkerParts = motionEditor.GetSelectedBodyParts();

	const bool rotationGizmoEnabled = mode == CustomizeMode::MotionEditor && region != nullptr &&
									  !previewController.IsPlaying() && !movementMode &&
									  motionEditor.HasMotionKeyframe(actionFrame);

	previewController.Render(renderer, region, attackEditor.GetDraft(), motionEditor.GetDraft(), editingCommonMotion,
							 motionEditor.HasDraft(), GetEditingMotionDataId(), motionEditor.GetSelectedBoneIndex(),
							 rotationGizmoEnabled);
	if (motionMode)
	{
		const int picked = previewController.ConsumePickedBodyPartIndex();

		if (!movementMode && picked != -1)
		{
			motionEditor.SelectBodyPart(previewController, picked == -2 ? -1 : picked, actionFrame);
		}

		motionEditor.ConsumeTranslationEdit(previewController, actionFrame);
	}

	if (previewController.rootMovementChanged)
	{
		previewController.rootMovementChanged = false;

		if (previewController.rootMovementGizmoEnabled)
		{
			const Vector3 offset = previewController.rootMovementOffset;

			if (editingCommonMotion)
			{
				motionEditor.GetRootOffsetKey() = offset;
				statusMessage = motionEditor.SetRootOffsetKeyframe(actionFrame);
			}
			else
			{
				motionEditor.UpdateAttackMovementKeyframe(attackEditor.GetDraft(), actionFrame,
														  Vector2(editingThrowPair && editingDefender ? -offset.x : offset.x, offset.y));
				if (editingThrowPair)
				{
					// 旧XYキーにZの枠がなければ同じフレームに作る。
					if (!motionEditor.HasRootOffsetKeyframe(actionFrame))
					{
						motionEditor.AddRootOffsetKeyframe(actionFrame);
					}
					motionEditor.GetRootOffsetKey() = Vector3(0.0f, 0.0f, offset.z);
					motionEditor.SetRootOffsetKeyframe(actionFrame);
				}
			}
		}
	}

	int gizmoBodyPartIndex = -1;
	int gizmoAxisIndex = -1;

	Quaternion gizmoLocalRotation = Quaternion::Identity;

	if (previewController.ConsumeGizmoRotationEdit(gizmoBodyPartIndex, gizmoAxisIndex, gizmoLocalRotation))
	{
		statusMessage = motionEditor.ApplyGizmoRotationEdit(gizmoBodyPartIndex, gizmoAxisIndex, actionFrame,
															GetPreviewTotalFrames(), gizmoLocalRotation);
	}

	const auto afterEdit = CaptureEditSnapshot();

	if (previewController.IsGizmoEditing() || editHistory.IsPending("gizmo") ||
		!CustomizeEditHistory::Equal(beforeEdit, afterEdit))
	{
		editHistory.Observe(beforeEdit, afterEdit, "gizmo", previewController.IsGizmoEditing(), false,
							EditHistoryTime());
	}
}

CustomizeEditSnapshot CustomizeAttackFlowController::CaptureEditSnapshot()
{
	CustomizeEditSnapshot snapshot;
	snapshot.attack = attackEditor.GetEditState();
	snapshot.motion = motionEditor.GetDraft();
	snapshot.motion.displayName = motionEditor.GetDisplayNameBuffer().data();
	snapshot.commonMotion = editingCommonMotion;
	snapshot.previewFrame = previewController.GetCurrentFrame();

	return snapshot;
}

void CustomizeAttackFlowController::RestoreEditSnapshot(const CustomizeEditSnapshot &snapshot)
{
	previewController.Stop();
	previewController.CancelGizmoEditing();
	motionEditor.EndIkEdit(previewController);

	if (!editingCommonMotion)
	{
		attackEditor.ApplyEditState(snapshot.attack);
	}

	previewController.SetCurrentFrame(snapshot.previewFrame);
	motionEditor.RestoreDraft(snapshot.motion, snapshot.previewFrame - 1);
	ClampPreviewCurrentFrame();
	motionEditor.RefreshFrameEditValues(GetPreviewActionFrame());
	attackMovementKeyOffset =
		motionEditor.GetAttackMovementOffsetAtFrame(attackEditor.GetDraft(), GetPreviewActionFrame());
	editorUI.ResetAfterHistory();
	// 描画用の値参照も復元直後に作り直す。空入力を使い、Undoボタンを二度実行しない。

	editorUI.Update(attackEditor, previewController, width, height, statusMessage, motionEditor,
					mode == CustomizeMode::MotionEditor, editingCommonMotion, editHistory.CanUndo(),
					editHistory.CanRedo());
}

void CustomizeAttackFlowController::ClampPreviewCurrentFrame()
{
	previewController.ClampCurrentFrame(GetPreviewTotalFrames());
}

int CustomizeAttackFlowController::GetPreviewTotalFrames() const
{
	if (editingCommonMotion)
	{
		return std::max(1, motionEditor.GetDraft().totalFrames);
	}

	const AttackData &draftAttack = attackEditor.GetDraft();

	return GetAttackTotalFrames(draftAttack.frame);
}

int CustomizeAttackFlowController::GetPreviewActionFrame() const
{
	return previewController.GetActionFrame();
}

std::string CustomizeAttackFlowController::GetEditingMotionDataId() const
{
	if (editingCommonMotion)
	{
		return editingCommonMotionId.empty() ? std::string(attackEditor.GetMotionDataIdBuffer().data())
											 : editingCommonMotionId;
	}

	return attackEditor.GetDraft().motionDataId;
}
