#pragma once

#include "Controller/CustomizeAttackEditorController.h"
#include "Controller/CustomizeMotionEditorController.h"
#include "Controller/CustomizePreviewController.h"
#include "Customize/CustomizeEditHistory.h"
#include "UI/CustomizeEditorUI.h"

#include <string>
#include <future>
#include <variant>

class LoadWorker;
class SaveWorker;

struct CustomizeAttackSlot
{
	CustomizeAttackCategory category;
	int index;
	bool commonThrow = false;
};

struct CustomizeCommonMotionSlot
{
	std::string name;
};

using CustomizeAttackTarget = std::variant<CustomizeAttackSlot, CustomizeCommonMotionSlot>;

struct PreparedAttackDraft
{
	CustomizeAttackEditorController attack;
	CustomizeMotionEditorController motion;
	/// <summary>投げ成立の相手役のポーズ下書き。</summary>
	CustomizeMotionEditorController partnerMotion;
	/// <summary>投げ成立の相手役の移動編集用下書き。</summary>
	CustomizeAttackEditorController partnerAttack;
	/// <summary>保存済みの0始まりのダメージ発生フレーム。未指定なら-1。</summary>
	int throwDamageFrame = -1;
	/// <summary>投げスロットに保存されている表示名。</summary>
	std::string throwName;
	std::string status;
	std::string commonMotionId;
};

class CustomizeAttackFlowController
{
  public:
	CustomizeAttackFlowController(int initialWidth, int initialHeight, CustomizeAttackTarget target);

	void Enter(LoadWorker *worker, SaveWorker *writer);
	static PreparedAttackDraft PrepareDraft(const CustomizeAttackTarget &target);
	void ApplyPreparedDraft(PreparedAttackDraft &&prepared);
	const CustomizeAttackTarget &GetTarget() const;
	void Exit();
	void Update();
	void DrawBackdrop(Renderer &renderer);
	void DrawPreview(Renderer &renderer);
	void SetThrowPreviewTexture(ID3D11ShaderResourceView* texture);
	void DrawInterface(Renderer &renderer);
	void OnResize(int newWidth, int newHeight);

  private:
	CustomizeAttackTarget target;
	int width;
	int height;
	CustomizeMode mode = CustomizeMode::AttackEditor;

	CustomizeAttackEditorController attackEditor;
	CustomizeEditorUI editorUI;
	CustomizeMotionEditorController motionEditor;
	/// <summary>成立編集で選択していない役のポーズ下書き。</summary>
	CustomizeMotionEditorController partnerMotionEditor;
	/// <summary>成立編集で選択していない役の移動編集用下書き。</summary>
	CustomizeAttackEditorController partnerAttackEditor;
	/// <summary>成立後の二体編集画面ならtrue。</summary>
	bool editingThrowPair = false;
	/// <summary>被投げ側の下書きを操作中ならtrue。</summary>
	bool editingDefender = false;
	/// <summary>次回の更新で役を切り替える要求。</summary>
	bool swapThrowRole = false;
	/// <summary>成立モーションの各役の終了フレーム数。</summary>
	std::array<int, 2> throwLengths{30, 30};
	/// <summary>成立モーション編集画面に表示する1始まりのダメージ発生フレーム。</summary>
	int throwDamageFrame = 1;
	/// <summary>成立エディターの名前入力欄。</summary>
	std::array<char, 128> throwName{};
	CustomizeEditHistory editHistory;
	/// <summary>成立編集で選択していない役のUndo・Redo履歴。</summary>
	CustomizeEditHistory partnerEditHistory;
	CustomizePreviewController previewController;

	DirectX::SimpleMath::Vector2 attackMovementKeyOffset = DirectX::SimpleMath::Vector2::Zero;
	bool editingCommonMotion = false;
	std::string editingCommonMotionId;
	std::string statusMessage;
	SaveWorker *saveWorker = nullptr;
	std::future<std::string> pendingSave;

	void NavigateBack();
	void UpdateThrowTimeline();
	void UpdateAttackEditorControls();
	CustomizeEditSnapshot CaptureEditSnapshot();
	void RestoreEditSnapshot(const CustomizeEditSnapshot &snapshot);
	void EnsureDraftAttackMotionDataId();
	void SaveDraftMotion();
	void ApplySaveResult();
	void UpdatePreviewPlayback();
	void RenderAttackPreview(Renderer &renderer, const RECT *region);
	void ClampPreviewCurrentFrame();

	int GetPreviewTotalFrames() const;
	int GetPreviewActionFrame() const;
	std::string GetEditingMotionDataId() const;
};
