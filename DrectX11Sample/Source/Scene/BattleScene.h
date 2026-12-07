#pragma once

#include "Scene/Scene.h"
#include "Component/CameraComponent.h"
#include "Component/TransformComponent.h"
#include "Data/BattleSetupData.h"
#include "Core/Renderer.h"
#include "System/DebugCameraControlSystem.h"
#include "Core/World.h"
#include "System/BattleResultSystem.h"

class BattleScene : public Scene
{
public:
	/// <summary>
	/// BattleScene を現在の描画サイズで初期化する。
	/// </summary>
	/// <param name="initialWidth">初期ウィンドウ幅。</param>
	/// <param name="initialHeight">初期ウィンドウ高さ。</param>
	BattleScene(int initialWidth, int initialHeight);
	/// <summary>
	/// BattleScene を現在の描画サイズとバトル開始設定で初期化する。
	/// </summary>
	/// <param name="initialWidth">初期ウィンドウ幅。</param>
	/// <param name="initialHeight">初期ウィンドウ高さ。</param>
	/// <param name="battleSetupData">1P/2Pの入力デバイスとキャラ選択情報。</param>
	/// <param name="isBattle">通常対戦ならtrue。</param>
	BattleScene(int initialWidth, int initialHeight, const BattleSetup::BattleSetupData& battleSetupData, bool isBattle = true);
	~BattleScene() override = default;

	/// <summary>準備済み素材を使って対戦用のWorldとカメラを初期化する。</summary>
	void Enter() override;
	/// <summary>対戦開始前に必要なモデル、画像、音源、対戦データを要求する。</summary>
	/// <param name="request">ワーカーへ渡すロード要求。</param>
	void DescribeLoad(SceneLoadRequest &request) const override;
	/// <summary>
	/// BattleScene が保持するデバッグ描画リソースと World を破棄する。
	/// </summary>
	void Exit() override;
	/// <summary>ポーズ・リセット要求を処理し、現在の試合段階に応じた更新を進める。</summary>
	void Update() override;
	/// <summary>
	/// メインカメラで BattleScene の World を描画し、Debug ビルドでは SceneView と ImGui も描画する。
	/// </summary>
	/// <param name="renderer">描画に使用する Renderer。</param>
	void Draw(Renderer& renderer) override;
	/// <summary>描画領域の変更を対戦カメラとHUDに反映する。</summary>
	/// <param name="width">新しい描画幅。</param>
	/// <param name="height">新しい描画高さ。</param>
	void OnResize(int width, int height) override;

	/// <summary>
	/// BattleScene が保持する World を取得する。
	/// </summary>
	/// <returns>変更可能な World。</returns>
	World& GetWorld() override;
	/// <summary>
	/// BattleScene が保持する World を読み取り専用で取得する。
	/// </summary>
	/// <returns>読み取り専用の World。</returns>
	const World& GetWorld() const override;

private:
	/// <summary>ポーズメニューの操作状態。</summary>
	struct BattlePauseMenu
	{
		// ポーズ画面を表示している場合はtrue。
		bool active = false;
		// ポーズを開いたプレイヤー番号。
		int ownerSide = 0;
		// 現在選択している項目。
		int selectedIndex = 0;
		// 前回の上下入力。長押しで連続移動しないために保持する。
		int previousDirection = 0;
		// 前回の決定押下。開く前からの押しっぱなしを無視する。
		bool previousSubmit = false;
	};

	/// <summary>トレーニングのリセット位置。</summary>
	enum class TrainingResetPosition
	{
		Center,
		Left,
		Right
	};

	// 対戦中の選手、ステージ、カメラ、HUDを保持するWorld。
	World world;
	// ラウンド番号、得点、決着理由を管理する試合の進行状態。
	BattleRoundState round;
	// 決着後に各プレイヤーが選んだ項目と確定状態。
	BattleResultMenu resultMenu;
	// 勝利演出に合わせてHUDに反映済みの得点。1P、2Pの順。
	std::array<int, 2> visibleRoundPoints{};
	// 開幕・決着・暗転演出に使う区間のフレーム数。
	BattleRoundTiming roundTiming;
	// ラウンドをまたいで使う投げ始動と投げ抜けの共通設定。
	std::shared_ptr<const ThrowData> commonThrow;
	// ラウンドをまたいで保持する投げスロット。
	std::unordered_map<std::string, ThrowSlotData> throwSlots;
	// 開幕演出を開始してからの経過フレーム。
	int introFrame = 0;
	// 再戦のフェードイン中で、対戦BGMの開始を待つ間はtrue。
	bool rematchFadeIn = false;
	// 決着演出を開始してからの経過フレーム。
	int endingFrame = 0;
	// 勝利演出が実際に始まった決着演出フレーム。未開始なら-1。
	int victoryStartFrame = -1;
	// 次ラウンドまたは再戦の初期化前に画面を暗転している間はtrue。
	bool roundFadeOut = false;
	// ラウンド開始時に黒画面から復帰している間はtrue。
	bool roundFadeIn = false;
	// 決着時のヒットストップを解除し、残りの動きを再開した場合はtrue。
	bool postStopMotionStarted = false;
	// 勝敗に応じた決着姿勢を開始した場合はtrue。
	bool victoryMotionStarted = false;
	// 今表示する演出バナーの素材ID。表示がない場合はnullptr。
	const char* roundBanner = nullptr;
	// 操作機器、キャラクター、キー設定を保持する対戦設定。
	BattleSetup::BattleSetupData setupData;
	// 通常対戦ならtrue、トレーニングならfalse。
	bool isBattle = true;
	// 直前に指定したリセット位置。方向入力がなければこの位置を使う。
	TrainingResetPosition trainingResetPosition = TrainingResetPosition::Center;
	// 初期化時に1Pを右、2Pを左へ置く場合はtrue。
	bool trainingSidesSwapped = false;
	// 入力と描画で共有するポーズの状態。
	BattlePauseMenu pauseMenu;
	// カメラとHUDへ渡す描画幅。単位はピクセル。
	int width;
	// カメラとHUDへ渡す描画高さ。単位はピクセル。
	int height;
	// 入力履歴の数字に使う共通のテクスチャビュー。
	ID3D11ShaderResourceView* hudNumberTexture = nullptr;

	/// <summary>
	/// BattleScene 内で使う仮 HUD 用 GameObject と数字テクスチャを初期化する。
	/// </summary>
	void InitializeBattleHUD();
	/// <summary>
	/// Enter 直後に必要な生成反映とキャッシュ更新だけを実行する。
	/// </summary>
	void RunInitialWorldSetup();
	/// <summary>試合の得点と対戦設定を保持し、ラウンド用のプレイヤー・カメラ・HUDを初期化する。</summary>
	void BuildRoundWorld();
	/// <summary>操作側のリセット入力を受け、記憶した位置でトレーニングを初期化する。</summary>
	/// <returns>今フレームにリセットした場合はtrue。</returns>
	bool TryResetTraining();
	/// <summary>ポーズの開閉と、開いた選手のメニュー入力を処理する。</summary>
	/// <returns>今フレームの対戦更新を止める場合はtrue。</returns>
	bool UpdatePauseMenu();
	/// <summary>トレーニング中の二人のX座標だけを交換する。</summary>
	void SwapTrainingPositions();
	/// <summary>再戦を予約し、初期化前の暗転を開始する。</summary>
	void RequestRematch();
	/// <summary>操作可能なラウンドを1フレーム進め、ダメージ反映後に決着を判定する。</summary>
	void RunActiveRound();
	/// <summary>ラウンド開始時の演出。開幕表示と待機モーションを進め、最後の待ち時間まで対戦操作を止める。</summary>
	void RunRoundIntro();
	/// <summary>ラウンド決着演出。操作を停止したまま、決着表示・モーション・暗転を順に進める。</summary>
	void RunRoundEnding();
	/// <summary>進行中の打撃、投げ始動、着地硬直、成立済みの投げが残っているか調べる。</summary>
	/// <returns>勝利演出で上書きできない行動が残っている場合はtrue。</returns>
	bool HasUnfinishedAttack() const;
	/// <summary>残りの技が終わった両者を勝利演出用の姿勢に切り替える。</summary>
	/// <param name="winner">勝者側。引き分けの場合は-1。</param>
	/// <param name="knockOut">HPによる決着の場合はtrue。</param>
	void StartRoundEndPoses(int winner, bool knockOut);
	/// <summary>ラウンド演出の文字と暗転を描画する。</summary>
	void DrawRoundPresentation();
	/// <summary>
	/// 指定カメラの View / Projection を使って World 内の描画対象を描画する。
	/// </summary>
	/// <param name="renderer">描画に使用する Renderer。</param>
	/// <param name="camera">描画視点として使う CameraComponent。</param>
	void DrawWorldWithCamera(Renderer& renderer, const CameraComponent& camera);
	/// <summary>
	/// BattleScene の HPバーとタイマーをゲームビューに重ねて描画する。
	/// </summary>
	void DrawBattleHUD(Renderer& renderer);
	/// <summary>
	/// 両者の決定が揃うまで結果画面を維持し、採用された操作で再戦または遷移する。
	/// </summary>
	void RunResultMenu();
	/// <summary>再戦の暗転が完了したら対戦を初期化し、暗転明けまで対戦BGMを待たせる。</summary>
	void RunRematchFadeOut();

#if defined(_DEBUG)
	TransformComponent debugSceneCameraTransform;
	CameraComponent debugSceneCamera;
	DebugCameraControlState debugSceneCameraControlState;
	Renderer::RenderTexture sceneViewRenderTexture;
	bool sceneViewHovered = false;
	int sceneViewWidth = 640;
	int sceneViewHeight = 360;

	/// <summary>
	/// Debug 用 SceneView のカメラ、操作状態、RenderTexture を初期化する。
	/// </summary>
	void InitializeDebugSceneView();
	/// <summary>
	/// SceneView 上にマウスがある時だけ、Debug 用カメラ操作と行列更新を行う。
	/// </summary>
	void UpdateDebugSceneViewCamera();
	/// <summary>
	/// Debug 用カメラで World を RenderTexture に描画し、ImGui の SceneView に表示する。
	/// </summary>
	/// <param name="renderer">SceneView 描画に使用する Renderer。</param>
	void DrawDebugSceneView(Renderer& renderer);
	/// <summary>
	/// Debug 表示が有効な時だけ、Player の PushBox / HurtBox / AttackBox を半透明 AABB で描画する。
	/// </summary>
	/// <param name="renderer">HitBox 描画に使用する Renderer。</param>
	void DrawDebugHitBoxes(Renderer& renderer);
#endif
};
