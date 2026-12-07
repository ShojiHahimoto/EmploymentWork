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
	// 投げ成立の相手役のポーズ下書き。
	CustomizeMotionEditorController partnerMotion;
	// 投げ成立の相手役の移動編集用下書き。
	CustomizeAttackEditorController partnerAttack;
	// 保存済みの0始まりのダメージ発生フレーム。未指定なら-1。
	int throwDamageFrame = -1;
	// 投げスロットに保存されている表示名。
	std::string throwName;
	std::string status;
	std::string commonMotionId;
};

class CustomizeAttackFlowController
{
  public:
	/// <summary>編集対象を保持する。下書きとプレビューの準備は Enter まで行わない。</summary>
	/// <param name="initialWidth">初期画面幅。</param>
	/// <param name="initialHeight">初期画面高さ。</param>
	/// <param name="target">技または汎用モーションの編集対象。</param>
	CustomizeAttackFlowController(int initialWidth, int initialHeight, CustomizeAttackTarget target);

	/// <summary>準備済みの下書きを使い、プレビューを初期化する。</summary>
	/// <param name="worker">画面内の追加読み込みに使う共通ワーカー。</param>
	/// <param name="writer">下書きの保存に使う専用ワーカー。</param>
	void Enter(LoadWorker *worker, SaveWorker *writer);
	/// <summary>技とモーションの下書きをGPUや共有キャッシュに触れずに準備する。</summary>
	/// <param name="target">選択した技または汎用モーション。</param>
	/// <returns>初期化済みの編集データ。</returns>
	static PreparedAttackDraft PrepareDraft(const CustomizeAttackTarget &target);
	/// <summary>ワーカーで準備した下書きを遷移先へ移す。</summary>
	/// <param name="prepared">編集開始時に使用する下書き。</param>
	void ApplyPreparedDraft(PreparedAttackDraft &&prepared);
	/// <summary>シーン遷移前に読み込む編集対象を取得する。</summary>
	/// <returns>このコントローラーが保持する技スロットまたは汎用モーション。</returns>
	const CustomizeAttackTarget &GetTarget() const;
	/// <summary>編集シーン固有のプレビューを解放する。モデルは共有キャッシュに残す。</summary>
	void Exit();
	void Update();
	/// <summary>編集画面の背景を描画する。</summary>
	/// <param name="renderer">描画先のレンダラー。</param>
	void DrawBackdrop(Renderer &renderer);
	/// <summary>編集対象の3Dプレビューを描画する。</summary>
	/// <param name="renderer">描画先のレンダラー。</param>
	void DrawPreview(Renderer &renderer);
	/// <summary>被投げ側プレビュー用の対戦カラーテクスチャを設定する。</summary>
	/// <param name="texture">シーンが所有する金色テクスチャ。</param>
	void SetThrowPreviewTexture(ID3D11ShaderResourceView* texture);
	/// <summary>プレビューの上に編集UIを描画する。</summary>
	/// <param name="renderer">描画先のレンダラー。</param>
	void DrawInterface(Renderer &renderer);
	/// <summary>
	/// ウィンドウサイズ変更後の ImGui 配置用サイズを更新する。
	/// </summary>
	/// <param name="newWidth">新しい幅。</param>
	/// <param name="newHeight">新しい高さ。</param>
	void OnResize(int newWidth, int newHeight);

  private:
	CustomizeAttackTarget target;
	int width;
	int height;
	CustomizeMode mode = CustomizeMode::AttackEditor;

	CustomizeAttackEditorController attackEditor;
	CustomizeEditorUI editorUI;
	CustomizeMotionEditorController motionEditor;
	// 成立編集で選択していない役のポーズ下書き。
	CustomizeMotionEditorController partnerMotionEditor;
	// 成立編集で選択していない役の移動編集用下書き。
	CustomizeAttackEditorController partnerAttackEditor;
	// 成立後の二体編集画面ならtrue。
	bool editingThrowPair = false;
	// 被投げ側の下書きを操作中ならtrue。
	bool editingDefender = false;
	// 次回の更新で役を切り替える要求。
	bool swapThrowRole = false;
	// 成立モーションの各役の終了フレーム数。
	std::array<int, 2> throwLengths{30, 30};
	// 成立モーション編集画面に表示する1始まりのダメージ発生フレーム。
	int throwDamageFrame = 1;
	// 成立エディターの名前入力欄。
	std::array<char, 128> throwName{};
	CustomizeEditHistory editHistory;
	// 成立編集で選択していない役のUndo・Redo履歴。
	CustomizeEditHistory partnerEditHistory;
	CustomizePreviewController previewController;

	DirectX::SimpleMath::Vector2 attackMovementKeyOffset = DirectX::SimpleMath::Vector2::Zero;
	bool editingCommonMotion = false;
	std::string editingCommonMotionId;
	std::string statusMessage;
	SaveWorker *saveWorker = nullptr;
	std::future<std::string> pendingSave;

	/// <summary>編集対象に対応するスロット一覧への遷移を予約する。</summary>
	void NavigateBack();
	/// <summary>二役の終了時刻から共通タイムラインの長さを設定する。</summary>
	void UpdateThrowTimeline();
	/// <summary>共通編集UIの操作結果を受け、保存と画面遷移を振り分ける。</summary>
	void UpdateAttackEditorControls();
	/// <summary>保存対象だけを複製し、現在フレームを復元用に付ける。</summary>
	/// <returns>カメラやコピー用姿勢を含まない編集状態。</returns>
	CustomizeEditSnapshot CaptureEditSnapshot();
	/// <summary>履歴の下書きを復元し、古い入力・Gizmoの捕捉を終了する。</summary>
	/// <param name="snapshot">復元する状態。</param>
	void RestoreEditSnapshot(const CustomizeEditSnapshot &snapshot);
	/// <summary>
	/// 編集中の技に、MotionData ID を割り当てる。
	/// </summary>
	void EnsureDraftAttackMotionDataId();
	/// <summary>
	/// 編集中の MotionData 下書きを JSON として保存する。
	/// </summary>
	void SaveDraftMotion();
	/// <summary>完了した保存結果を画面に反映する。</summary>
	void ApplySaveResult();
	/// <summary>
	/// 再生中なら表示フレームを 1 つ進め、技プレビュー終端に到達したら停止する。
	/// </summary>
	void UpdatePreviewPlayback();
	/// <summary>
	/// プレビュー用カメラでモデルを描画する。本体矩形が渡された場合はバックバッファへ直接描画する。
	/// </summary>
	/// <param name="renderer">描画に使う Renderer。</param>
	/// <param name="region">本体の描画矩形。nullptr の場合は従来の RenderTexture。</param>
	void RenderAttackPreview(Renderer &renderer, const RECT *region);
	/// <summary>
	/// 現在フレームを、0F の Idle を含むプレビュー表示範囲内へ収める。
	/// </summary>
	void ClampPreviewCurrentFrame();

	/// <summary>
	/// AttackFrameData の新しい発生フレーム定義から、内部処理上の攻撃総フレーム数を取得する。
	/// </summary>
	/// <returns>最低 1F を保証した総フレーム数。プレビュー表示では 0F Idle を含めて 0..この値まで表示する。</returns>
	int GetPreviewTotalFrames() const;
	/// <summary>
	/// プレビュー表示フレームを、内部の PlayerActionState::actionFrame 相当へ変換する。
	/// </summary>
	/// <returns>0F Idle は -1、1F 以降は 0 始まりの内部 actionFrame。</returns>
	int GetPreviewActionFrame() const;
	/// <summary>
	/// 現在の編集対象から、読み書きする MotionData ID を取得する。
	/// </summary>
	/// <returns>Common 編集中は Common ID、Attack 編集中は AttackData の motionDataId。</returns>
	std::string GetEditingMotionDataId() const;
};
