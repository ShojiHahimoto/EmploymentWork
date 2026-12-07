#pragma once

#include "Controller/CustomizeCharacterEditorController.h"
#include "Core/Renderer.h"
#include "UI/UIRoot.h"

#include <future>

class SaveWorker;
class World;
struct SceneLoadRequest;

class CustomizeCharacterFlowController
{
public:
	/// <summary>初期画面サイズと編集対象を保持する。</summary>
	/// <param name="width">初期画面幅。</param>
	/// <param name="height">初期画面高さ。</param>
	CustomizeCharacterFlowController(int width, int height);
	/// <summary>共通エディター素材とプレビューのモデルおよび汎用モーションを要求する。</summary>
	/// <param name="request">シーン遷移時のロード要求。</param>
	void DescribeLoad(SceneLoadRequest &request) const;
	/// <summary>準備済みの下書きを受け取る。</summary>
	/// <param name="prepared">ロードワーカーが準備した下書きと技一覧。</param>
	void ApplyPrepared(CustomizeCharacterEditorController prepared);
	/// <summary>入力と待機プレビューを開始する。</summary>
	/// <param name="world">プレビュー用 World。</param>
	/// <param name="writer">キャラクター保存ワーカー。</param>
	void Enter(World &world, SaveWorker *writer);
	/// <summary>プレビュー用の描画リソースを解放する。</summary>
	void Exit();
	/// <summary>入力を処理し、プレビューを一フレーム進める。</summary>
	/// <param name="world">プレビュー用 World。</param>
	void Update(World &world);
	/// <summary>プレビューと操作パネルを順に描画する。</summary>
	/// <param name="world">プレビュー用 World。</param>
	/// <param name="renderer">専用UIの描画先。</param>
	void Draw(World &world, Renderer &renderer) const;
	/// <summary>更新先の画面サイズを設定する。</summary>
	/// <param name="width">新しい画面幅。</param>
	/// <param name="height">新しい画面高さ。</param>
	void Resize(int width, int height);

private:
	using SlotGroup = std::array<CustomizeCharacterAttackSlotDraft, 4>;
	struct Snapshot
	{
		std::string name;
		std::array<SlotGroup, 3> groups;
		// 前後の投げ割り当てをUndo・Redoで復元する。
		std::array<std::string, 2> throws;
	};

	/// <summary>名前と全割り当てを履歴用に取得する。</summary>
	/// <returns>現在の編集状態。</returns>
	Snapshot Capture() const;
	/// <summary>履歴の名前と割り当てを下書きへ戻す。</summary>
	/// <param name="snapshot">適用する編集状態。</param>
	void Restore(const Snapshot &snapshot);
	/// <summary>名前欄の連続入力を一操作として確定する。</summary>
	void CommitName();
	/// <summary>変更前の状態を履歴に積み、古い分岐を破棄する。</summary>
	/// <param name="before">変更前の編集状態。</param>
	void Record(Snapshot before);
	/// <summary>最後に確定した編集を取り消す。</summary>
	void Undo();
	/// <summary>取り消した編集をやり直す。</summary>
	void Redo();
	/// <summary>共通ヘッダーと二つのリストを登録して入力を処理する。</summary>
	void BuildUI();
	/// <summary>編集対象の技スロットをカテゴリ別のスクロール領域に並べる。</summary>
	/// <param name="bounds">割り当てパネル内の表示領域。</param>
	void BuildSlots(const GameUI::Rect &bounds);
	/// <summary>選択中の割り当て枠に対応する作成済み技だけを右に表示する。</summary>
	/// <param name="bounds">右パネルの内側矩形。</param>
	void BuildPicker(const GameUI::Rect &bounds);
	/// <summary>ボタンとキャンセル入力を編集・保存・プレビューへ振り分ける。</summary>
	/// <param name="world">プレビュー用 World。</param>
	/// <param name="wasEditingText">入力処理の前に名前欄を編集中だったか。</param>
	void ApplyUI(World &world, bool wasEditingText);
	/// <summary>技のフレーム情報と必要な場合だけコマンドを描画する。</summary>
	/// <param name="id">行の入力ID。</param>
	/// <param name="attack">値を表示する技。</param>
	/// <param name="bounds">フレーム情報とコマンドの領域。</param>
	/// <param name="command">必殺技の方向列も表示するか。</param>
	void AddAttackFields(std::string_view id, const AttackData &attack, const GameUI::Rect &bounds, bool command);
	/// <summary>保存中でなければキャラクタースロット一覧に戻る。</summary>
	void NavigateBack();
	/// <summary>クリック時点の下書きを共通保存ワーカーに渡す。</summary>
	void Save();
	/// <summary>保存完了を待機せずに取得し、結果を表示する。</summary>
	void PollSave();
	/// <summary>位置・速度・状態・モーションを初期化し、指定の技を最初から再生する。</summary>
	/// <param name="world">プレビュー専用 World。</param>
	/// <param name="attack">再生する技。nullptr の場合は待機から開始。</param>
	void ResetPreview(World &world, const AttackData *attack);
	/// <summary>対戦と同じ順で一体分の状態、重力、実移動、着地と姿勢を更新する。</summary>
	/// <param name="world">プレビュー専用 World。</param>
	void UpdatePreview(World &world);
	/// <summary>表示領域以上の解像度でプレビューの描画先を確保する。</summary>
	void ResizePreviewTexture();
	/// <summary>キャラを追うカメラでプレビューを描画する。</summary>
	/// <param name="world">プレビュー用 World。</param>
	void DrawPreview(World &world) const;
	GameUI::Rect previewRegion;
	GameUI::Rect pickerRegion;

	CustomizeCharacterEditorController editor;
	GameUI::Root root;
	mutable Renderer::RenderTexture preview;
	SaveWorker *saveWorker = nullptr;
	std::future<std::string> pendingSave;
	std::string status;
	std::string name;
	std::optional<Snapshot> nameEdit;
	std::vector<Snapshot> undo;
	std::vector<Snapshot> redo;
	std::vector<size_t> pickerRows;
	bool pendingAirAttack = false;
	int airborneFrames = 0;
	bool initialAction = false;
	bool pickerOpen = false;
	// 投げ候補を選択中の方向。未選択なら通常技候補を使う。
	std::optional<bool> pickingBackThrow;
	int slotScroll = 0;
	int pickerScroll = 0;
	int width;
	int height;
};
