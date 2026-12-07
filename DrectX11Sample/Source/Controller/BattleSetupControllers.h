#pragma once

#include "Data/BattleSetupData.h"
#include "Input/InputConfigLoader.h"
#include "Core/Renderer.h"
#include "UI/UIRoot.h"

#include <array>
#include <future>
#include <optional>
#include <string>
#include <vector>

class SaveWorker;

enum class BattleSetupCaptureDevice
{
	Keyboard,
	Gamepad
};

enum class BattleSetupCaptureTarget
{
	None,
	MoveLeft,
	MoveRight,
	MoveDown,
	MoveUp,
	AttackA,
	AttackB,
	AttackX,
	AttackY,
	Throw
};

struct BattleSetupCharacterSlotSummary
{
	// 保存済みキャラクターを選べる枠ならtrue。
	bool hasSavedData = false;
	// キャラクターの保存用ID。
	std::string characterId;
	// パラメータと技一覧を読むフォルダ。
	std::string characterFolderPath;
	// キャラクター一覧に表示する名前。
	std::string characterName;
	// 地上・空中・必殺技の順に並ぶABXYの技名。
	std::array<std::array<std::string, 4>, 3> attackNames;
};

enum class BattleSetupControl : size_t { Left, Right, Up, Down, Confirm, Cancel, Count };
using BattleSetupControls = std::array<bool, static_cast<size_t>(BattleSetupControl::Count)>;

// Scene-owned editing state shared by the focused setup controllers.
struct BattleSetupSession
{
	// 確定時に対戦シーンへ渡す編集中の設定。
	BattleSetup::BattleSetupData setupData = BattleSetup::CreateDefaultBattleSetupData();
	// 選択可能な枠と表示内容を保持する一覧。
	std::array<BattleSetupCharacterSlotSummary, BattleSetup::CharacterSlotCount> characterSlotSummaries = {};
	// キーボード用プリセットの一覧。
	std::vector<Input::NamedInputConfig> keyboardInputConfigs;
	// パッド用プリセットの一覧。
	std::vector<Input::NamedInputConfig> gamepadInputConfigs;
	// 対戦枠ごとのキャラクター決定状態。
	std::array<bool, Input::MaxPlayers> characterConfirmed = {};
	// 対戦枠ごとの準備完了状態。
	std::array<bool, Input::MaxPlayers> ready = {};
	// CPUを割り当てた対戦枠。人間同士の場合は-1。
	int cpuSide = -1;
	// 直近の操作を受け、表示上の対象となる対戦枠。
	int activeSide = 0;
	// 設定の検証失敗などを画面に表示するメッセージ。
	std::string statusMessage;
	// 画面配置に使う描画幅。
	int width = 0;
	// 画面配置に使う描画高さ。
	int height = 0;
	// 入力割り当てを待っている対戦枠。
	int capturingPlayerIndex = -1;
	// 取得開始時の押しっぱなしを避けるための待機値。対象キーがすべて離れると0になる。
	int captureWaitFrames = 0;
	// プリセットの割り当てを編集中ならtrue。
	bool creatingInputConfig = false;
	// キーコン編集を開いた対戦枠。閉じている場合は-1。
	int editingInputConfigPlayerIndex = -1;
	// 編集中のプリセットの機器種別。
	BattleSetup::InputDeviceKind editingInputConfigDeviceKind = BattleSetup::InputDeviceKind::Keyboard;
	// 割り当て入力の取得元となる機器種別。
	BattleSetupCaptureDevice capturingDevice = BattleSetupCaptureDevice::Keyboard;
	// 取得した入力を割り当てる項目。Noneなら入力待ちではない。
	BattleSetupCaptureTarget capturingTarget = BattleSetupCaptureTarget::None;
	// 保存前のキーボード割り当て。
	BattleSetup::KeyboardKeyConfig draftKeyboardConfig;
	// 保存前のパッド割り当て。
	BattleSetup::GamepadKeyConfig draftGamepadConfig;
};

class BattleSetupControllerContext
{
protected:
	/// <summary>
	/// 共有するセットアップ状態への参照を各コントローラーに結び付ける。
	/// </summary>
	/// <param name="session">各担当Controllerが共有するセットアップ状態。</param>
	explicit BattleSetupControllerContext(BattleSetupSession& session);

	BattleSetupSession& session;
};

class BattleSetupDeviceAssignmentController : protected BattleSetupControllerContext
{
public:
	/// <summary>
	/// デバイス割り当てを編集する共有セットアップ状態を受け取る。
	/// </summary>
	/// <param name="session">デバイス設定を保持する共有状態。</param>
	explicit BattleSetupDeviceAssignmentController(BattleSetupSession& session);
	/// <summary>全機器の入力を独立して反映し、決定済みの側は他の機器に取らせない。</summary>
	/// <param name="controls">キーボード、続いて各パッドの押下エッジ。</param>
	void Update(const std::vector<BattleSetupControls>& controls);
	/// <summary>機器の決定状態に応じて中央または左上からアイコンを配置する。</summary>
	void BuildUI(GameUI::Root& root) const;
	bool IsComplete() const;
	/// <summary>未決定の機器からタイトルへ戻る要求があったか返す。</summary>
	/// <returns>今フレームに戻る要求があればtrue。</returns>
	bool WantsTitle() const;
	void Reset();

private:
	BattleSetup::BattleSetupData& setupData;
	std::array<int, Input::MaxPlayers> lockedDevices{-1, -1};
	bool titleRequested = false; // 未決定の機器から受けた、今フレームの戻る要求。
	std::vector<int> deviceSides;
};

class BattleSetupCharacterSelectionController : protected BattleSetupControllerContext
{
public:
	/// <summary>
	/// キャラクター選択を編集する共有セットアップ状態を受け取る。
	/// </summary>
	/// <param name="session">キャラクタースロット選択を保持する共有状態。</param>
	explicit BattleSetupCharacterSelectionController(BattleSetupSession& session);
	/// <summary>
	/// CharacterData 配下の固定スロットを確認し、選択 UI に表示する名前を更新する。
	/// </summary>
	void RefreshCharacterSlotSummaries();
	void SelectFirst();
	void MoveSelection(int playerIndex, int horizontal, int vertical);
	void SelectCharacter(int playerIndex, int slotIndex);
	void BuildRoster(GameUI::Root& root, const GameUI::Rect& bounds, bool enabled) const;
	void BuildSummary(GameUI::Root& root, int playerIndex, const GameUI::Rect& bounds);
	/// <summary>
	/// 選択対象スロットに読み込み可能なキャラクターデータがあるか確認する。
	/// </summary>
	/// <param name="slotIndex">確認するキャラクタースロット番号。</param>
	/// <returns>保存済みデータが揃っていれば true。</returns>
	bool HasSavedCharacterSlot(int slotIndex) const;

private:
	BattleSetup::BattleSetupData& setupData;
	std::array<BattleSetupCharacterSlotSummary, BattleSetup::CharacterSlotCount>& characterSlotSummaries;
	std::array<int, Input::MaxPlayers> attackScroll{};
};

class BattleSetupInputConfigController : protected BattleSetupControllerContext
{
public:
	/// <summary>
	/// キーコン編集と入力キャプチャに使う共有セットアップ状態を受け取る。
	/// </summary>
	/// <param name="session">キーコン設定と編集状態を保持する共有状態。</param>
	explicit BattleSetupInputConfigController(BattleSetupSession& session);

	/// <summary>
	/// 保存済みキーコンフィグ一覧を Keyboard / Gamepad ごとに読み直す。
	/// </summary>
	void RefreshInputConfigSummaries();
	/// <summary>キーコンフィグの保存に使うワーカーを借りる。</summary>
	/// <param name="writer">ゲームが所有する保存ワーカー。</param>
	void SetSaveWorker(SaveWorker *writer);
	/// <summary>保存済み設定を、ファイルを読み直さず一覧と対象プレイヤーに反映する。</summary>
	void ApplyInputConfigSave();
	/// <summary>キーコンフィグの保存結果を受け取っていないか確認する。</summary>
	/// <returns>未受け取りならtrue。</returns>
	bool IsSaving() const;
	/// <summary>
	/// キーコンフィグ入力待ち中なら、押されたキーまたはボタンを対象項目へ反映する。
	/// </summary>
	void UpdateBindingCapture();
	void Open(int playerIndex);
	/// <summary>選択した機器種別の固定プリセットを循環し、その設定を適用する。</summary>
	void CyclePreset(int playerIndex, int direction);
	std::string PresetLabel(int playerIndex) const;
	void BuildUI(GameUI::Root& root, const GameUI::Rect& bounds);
	/// <summary>割り当て設定のボタン操作を処理し、ポインターで選んだ位置も保持する。</summary>
	void HandleUI(const GameUI::Root& root);
	/// <summary>縦の割り当て欄と横並びの保存・キャンセルを画面配置どおりに移動する。</summary>
	/// <param name="horizontal">左右の移動方向。</param>
	/// <param name="vertical">上下の移動方向。下が正。</param>
	void MoveEditorFocus(int horizontal, int vertical);
	void Close();
	int Owner() const;

private:
	BattleSetup::BattleSetupData& setupData;
	std::vector<Input::NamedInputConfig>& keyboardInputConfigs;
	std::vector<Input::NamedInputConfig>& gamepadInputConfigs;
	std::string& statusMessage;
	int& capturingPlayerIndex;
	int& captureWaitFrames;
	bool& creatingInputConfig;
	int& editingInputConfigPlayerIndex;
	BattleSetup::InputDeviceKind& editingInputConfigDeviceKind;
	BattleSetupCaptureDevice& capturingDevice;
	BattleSetupCaptureTarget& capturingTarget;
	BattleSetup::KeyboardKeyConfig& draftKeyboardConfig;
	BattleSetup::GamepadKeyConfig& draftGamepadConfig;
	SaveWorker *saveWorker = nullptr;
	std::future<std::optional<Input::NamedInputConfig>> pendingSave;
	int savingPlayerIndex = -1;

	int owner = -1;
	int editorFocus = 0;
	int PresetIndex(int playerIndex) const;
	void BuildConfigEditor(GameUI::Root& root, const GameUI::Rect& bounds);
	/// <summary>
	/// 現在選択中のカスタム枠を編集用コピーへ取り込む。
	/// </summary>
	/// <param name="playerIndex">作成対象の Player 番号。</param>
	void BeginPresetEdit(int playerIndex);
	/// <summary>
	/// 編集用コピーを破棄し、選択中のプリセットは維持する。
	/// </summary>
	void CancelPresetEdit();
	/// <summary>
	/// 編集中のキーコンフィグで、同じ機器種別の固定枠を上書きする。
	/// </summary>
	void SaveDraftInputConfig();
	/// <summary>
	/// 保存済みキーコンフィグを指定プレイヤーの現在設定へ反映する。
	/// </summary>
	/// <param name="playerIndex">適用先 Player 番号。</param>
	/// <param name="config">適用する保存済みキーコンフィグ。</param>
	void ApplyNamedInputConfig(int playerIndex, const Input::NamedInputConfig& config);
	/// <summary>
	/// 指定項目のキーコンフィグ入力待ちを開始する。
	/// </summary>
	/// <param name="playerIndex">設定する Player 番号。</param>
	/// <param name="device">入力を待つデバイス種別。</param>
	/// <param name="target">変更対象の入力項目。</param>
	void BeginBindingCapture(int playerIndex, BattleSetupCaptureDevice device, BattleSetupCaptureTarget target);
	/// <summary>キーを割り当て、使用済みなら元の項目と交換する。</summary>
	/// <param name="key">取得したキー。</param>
	void ApplyCapturedKeyboardKey(Input::KeyboardKey key);
	/// <summary>パッドのボタンを割り当て、使用済みなら元の項目と交換する。</summary>
	/// <param name="button">取得したボタン。</param>
	void ApplyCapturedGamepadButton(Input::GamepadButton button);
};

class BattleSetupFlowController : protected BattleSetupControllerContext
{
public:
	/// <summary>
	/// 各セットアップ担当Controllerと画面配置の初期サイズを設定する。
	/// </summary>
	/// <param name="session">セットアップ全体で共有するデータ。</param>
	/// <param name="initialWidth">初期ウィンドウ幅。</param>
	/// <param name="initialHeight">初期ウィンドウ高さ。</param>
	/// <param name="isBattle">通常対戦のセットアップならtrue。</param>
	BattleSetupFlowController(BattleSetupSession& session, int initialWidth, int initialHeight, bool isBattle);

	/// <summary>
	/// UI 入力マップへ切り替え、準備済み一覧を使う。
	/// </summary>
	/// <param name="writer">入力設定の保存先ワーカー。</param>
	/// <param name="resumeCharacterSelection">対戦後にキャラ選択から再開する場合はtrue。</param>
	void Enter(SaveWorker *writer, bool resumeCharacterSelection);
	/// <summary>
	/// セットアップ専用の終了時処理を行う。World の解放は Scene が担当する。
	/// </summary>
	void Exit();
	/// <summary>
	/// キーコンフィグの入力待ちがあれば、次に押されたキーまたはボタンを取り込む。
	/// </summary>
	void Update();
	/// <summary>
	/// セットアップ画面の各担当コントローラーへ描画を委譲する。
	/// </summary>
	/// <param name="renderer">描画に使用する Renderer。</param>
	void Draw(Renderer& renderer);
	/// <summary>
	/// ウィンドウサイズ変更後の保持サイズを更新する。
	/// </summary>
	/// <param name="newWidth">新しい幅。</param>
	/// <param name="newHeight">新しい高さ。</param>
	void OnResize(int newWidth, int newHeight);

private:
	BattleSetup::BattleSetupData& setupData;
	std::string& statusMessage;
	int& width;
	int& height;

	BattleSetupDeviceAssignmentController deviceAssignmentController;
	BattleSetupCharacterSelectionController characterSelectionController;
	BattleSetupInputConfigController inputConfigController;
	GameUI::Root root;
	std::vector<BattleSetupControls> previousControls;
	std::array<bool, Input::MaxPlayers> readyFocused{};
	bool selectingCharacters = false;
	// セットアップ完了後に通常対戦へ入るならtrue。
	bool isBattle;

	/// <summary>現在の画面を共通UIへ登録し、マウス操作を担当処理へ渡す。</summary>
	void BuildUI(GameUI::InputFrame frame);
	/// <summary>キーコン操作とは分離して、機器ごとの押下エッジを処理する。</summary>
	void UpdateSetupUI();
	/// <summary>人間同士、または人間とCPUのキャラクター選択へ機器ごとの入力を配る。</summary>
	/// <param name="controls">機器ごとの今フレームの押下。</param>
	void UpdateCharacters(const std::vector<BattleSetupControls>& controls);
	/// <summary>キャラクター選択と準備状態を操作する。準備完了中は取消だけを受ける。</summary>
	/// <param name="playerIndex">操作対象の対戦枠。</param>
	/// <param name="controls">対象を操作する機器の今フレームの押下。</param>
	void HandleCharacterInput(int playerIndex, const BattleSetupControls& controls);
	/// <summary>指定枠を準備完了にし、両者の準備が揃えば対戦開始を試みる。</summary>
	/// <param name="playerIndex">準備完了にする対戦枠。</param>
	void MarkReady(int playerIndex);
	/// <summary>キャラ選択から入力機器選択へ戻し、機器選択からはタイトルへ戻す。</summary>
	void GoBack();
	/// <summary>
	/// 現在のバトル開始設定が実行可能か検証する。
	/// </summary>
	/// <param name="outMessage">検証結果の表示メッセージ。</param>
	/// <returns>バトル開始可能なら true。</returns>
	bool ValidateSetup(std::string& outMessage) const;
	/// <summary>
	/// 現在の設定を BattleScene へ渡して、バトル開始を予約する。
	/// </summary>
	void StartBattle();
	/// <summary>
	/// TitleScene への切り替えを予約する。
	/// </summary>
	void RequestTitleScene();
};
