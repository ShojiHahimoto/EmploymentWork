#pragma once

#include "Controller/CustomizeAttackEditorController.h"
#include "Controller/CustomizeCharacterEditorController.h"
#include "Customize/CustomizeTypes.h"
#include "Core/Renderer.h"
#include "UI/UIRoot.h"
#include <future>

#include <string>

class LoadWorker;
class SaveWorker;

class CustomizeFlowController
{
  public:
	/// <summary>指定した階層とカテゴリで選択画面を準備する。</summary>
	/// <param name="initialWidth">初期画面幅。</param>
	/// <param name="initialHeight">初期画面高さ。</param>
	/// <param name="initialMode">選択画面の開始階層。</param>
	/// <param name="category">選択中の技カテゴリ。</param>
	CustomizeFlowController(int initialWidth, int initialHeight, CustomizeMode initialMode,
		CustomizeAttackCategory category);

	/// <summary>選択画面の入力とスロット一覧を準備する。</summary>
	/// <param name="worker">一覧取得に使う共通ロードワーカー。</param>
	/// <param name="writer">削除に使う共通保存ワーカー。</param>
	void Enter(LoadWorker *worker, SaveWorker *writer);
	void Update();
	void DrawInterface(Renderer &renderer);
	/// <summary>
	/// ウィンドウサイズ変更後の ImGui 配置用サイズを更新する。
	/// </summary>
	/// <param name="newWidth">新しい幅。</param>
	/// <param name="newHeight">新しい高さ。</param>
	void OnResize(int newWidth, int newHeight);
	/// <summary>表示方式によらず、メニュー選択を次の更新へ予約する。</summary>
	/// <param name="character">trueはキャラクター作成、falseは技作成。</param>
	void RequestCreationMenu(bool character);

  private:

	CustomizeMode mode = CustomizeMode::MainMenu;
	int creationMenuSelection = 0; // 0:技作成、1:キャラクター作成。今後の専用UIも共有する。
	GameUI::Root creationMenuInput;
	int previousMenuDirection = 0;
	int pendingMenuRequest = -1; // imguiが残っている際、Draw内の処理で繊維しないための保持用の変数
	bool menuSubmitReady = false; // 決定入力の連続入力を防ぐ。
#if defined(_DEBUG)
	bool pendingCommonMotionRequest = false;
	/// <summary>次回更新で成立後の投げエディターを開く要求。</summary>
	// 次に開く成立スロットID。空なら遷移要求なし。
	std::string pendingThrowMotion;
	// 投げメニューに表示する前後別の保存名。
	std::array<std::array<std::string, ThrowSlotCount>, 2> throwSlotNames;
	bool pendingThrowEditor = false;
#endif
	/// <summary>共通UIアクションと表示側の要求を消費する。遷移処理をImGuiから切り離す。</summary>
	void UpdateCreationMenu();
	void UpdateMenuPointer(GameUI::Root &root, const GameUI::InputFrame &frame, int &selection, bool categories);
	void DrawSelectionMenu(Renderer &renderer, int selection, bool categories);
	GameUI::Rect MenuButtonRect(int index, bool categories) const;
	/// <summary>画像比率を維持して基準1672x941画面を中央配置する。</summary>
	/// <param name="rectangle">基準矩形。</param>
	/// <returns>画面上の矩形。</returns>
	GameUI::Rect MapMenuRect(const GameUI::Rect &rectangle) const;
	CustomizeAttackCategory selectedCategory = CustomizeAttackCategory::Ground;
	int width = 0;
	int height = 0;

	CustomizeAttackEditorController attackEditor;
	CustomizeCharacterEditorController characterEditor;
	LoadWorker *loadWorker = nullptr;
	std::future<CustomizeAttackEditorController> pendingAttackSummaries;
	std::future<CustomizeCharacterEditorController> pendingCharacterSummaries;

	/// <summary>
	/// UI Cancel が押されたか確認する。
	/// </summary>
	/// <returns>Cancel が今フレーム押された場合は true。</returns>
	bool WasCancelTriggered();
	/// <summary>
	/// タイトルシーンへの切り替えを予約する。
	/// </summary>
	void RequestTitleScene();
	/// <summary>
	/// 現在のカスタマイズ階層から一段戻る。
	/// </summary>
	void NavigateBack();

#if defined(_DEBUG)
	void DrawDebugMenu();
#endif
	/// <summary>
	/// 専用UIと共通アクションの操作からカテゴリを確定する。描画時には遷移しない。
	/// </summary>
	void UpdateAttackCategorySelect();
	GameUI::Root categoryMenuInput;
	int categoryMenuSelection = 0;
	int previousCategoryDirection = 0;
	bool categorySubmitReady = false;
	/// <summary>スロット一覧のポインターと共通アクションを処理する。</summary>
	void UpdateSlots();
	/// <summary>技とキャラクターで共通のスロット一覧を描画する。</summary>
	/// <param name="renderer">専用UIの描画先。</param>
	void DrawSlots(Renderer &renderer) const;
	/// <summary>一覧に入る際にページと操作欄の状態を初期化する。</summary>
	void ResetSlots();
	/// <summary>確認済みスロットの保存ファイルを削除するよう依頼する。</summary>
	void DeleteSlot();
	/// <summary>キャラクターの一覧を表示中か確認する。</summary>
	/// <returns>キャラクター一覧なら true。</returns>
	bool IsCharacterList() const;
	/// <summary>指定スロットに保存データがあるか確認する。</summary>
	/// <param name="slot">ページをまたいだスロット番号。</param>
	/// <returns>保存済みなら true。</returns>
	bool SlotOccupied(int slot) const;
	/// <summary>一覧の読み込みまたは削除が完了していないか確認する。</summary>
	/// <returns>スロット操作を待機させる間は true。</returns>
	bool SlotsLoading() const;
	/// <summary>ページ内のスロットの基準座標を取得する。</summary>
	/// <param name="index">ページ内の番号。</param>
	/// <returns>描画と入力に共通する矩形。</returns>
	GameUI::Rect SlotRect(int index) const;
	/// <summary>展開中の操作ボタンの基準座標を取得する。</summary>
	/// <param name="index">操作欄内の番号。</param>
	/// <returns>操作ボタンの矩形。</returns>
	GameUI::Rect SlotActionRect(int index) const;
	GameUI::Root slotInput;
	int slotPage = 0;
	int slotFocus = 0;
	int slotAction = -1;
	int slotDirection = 0;
	bool slotHighlighted = true;
	bool confirmDelete = false;
	std::wstring slotStatus;
	SaveWorker *saveWorker = nullptr;
	std::future<int> pendingDelete;
#if defined(_DEBUG)
	void DrawCommonMotionSelect();
	void SelectCommonMotionSlot(int slotIndex);
#endif
	/// <summary>技の編集シーンへの遷移を予約する。</summary>
	/// <param name="category">技のカテゴリ。</param>
	/// <param name="slotIndex">カテゴリ内のスロット番号。</param>
	void SelectAttackSlot(CustomizeAttackCategory category, int slotIndex);

	/// <summary>
	/// 選択カテゴリのスロット JSON を確認し、一覧表示用の保存済み名を更新する。
	/// </summary>
	/// <param name="category">更新する技カテゴリ。</param>
	void RefreshAttackSlotSummaries(CustomizeAttackCategory category);
	/// <summary>キャラクター一覧の読み込みを共通ワーカーへ依頼する。</summary>
	void RefreshCharacterSlotSummaries();
	/// <summary>一覧が表示中の場合だけ完了結果を反映する。</summary>
	void ApplyPreparedSummaries();
};
