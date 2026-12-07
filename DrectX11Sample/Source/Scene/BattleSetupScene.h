#pragma once

#include "Controller/BattleSetupControllers.h"
#include "Scene/Scene.h"
#include "Core/World.h"

class BattleSetupScene : public Scene
{
public:
	/// <summary>
	/// セットアップ用データと画面フロー担当コントローラーを初期化する。
	/// </summary>
	/// <param name="initialWidth">初期ウィンドウ幅。</param>
	/// <param name="initialHeight">初期ウィンドウ高さ。</param>
	/// <param name="isBattle">通常対戦のセットアップならtrue。</param>
	BattleSetupScene(int initialWidth, int initialHeight, bool isBattle = true);
	/// <summary>前の試合のデバイスとキャラクター設定を保持してセットアップへ戻る。</summary>
	/// <param name="initialWidth">初期ウィンドウ幅。</param>
	/// <param name="initialHeight">初期ウィンドウ高さ。</param>
	/// <param name="previousMatch">引き継ぐ対戦設定。</param>
	/// <param name="isBattle">引き続き通常対戦を行う場合はtrue。</param>
	BattleSetupScene(int initialWidth, int initialHeight, const BattleSetup::BattleSetupData& previousMatch, bool isBattle = true);
	~BattleSetupScene() override = default;

	/// <summary>
	/// セットアップ画面の開始処理をControllerへ委譲する。
	/// </summary>
	void Enter() override;
	/// <summary>対戦設定のキャラクターと入力設定一覧を遷移前に準備する。</summary>
	/// <param name="request">ワーカーへ渡すロード要求。</param>
	void DescribeLoad(SceneLoadRequest &request) const override;
	/// <summary>
	/// Controllerを終了し、Sceneが所有するWorldを解放する。
	/// </summary>
	void Exit() override;
	/// <summary>
	/// セットアップ処理の更新をControllerへ委譲する。
	/// </summary>
	void Update() override;
	/// <summary>
	/// セットアップ画面の描画をControllerへ委譲する。
	/// </summary>
	/// <param name="renderer">Scene描画に使う Renderer。</param>
	void Draw(Renderer& renderer) override;
	/// <summary>
	/// 新しい画面サイズをControllerへ通知する。
	/// </summary>
	/// <param name="newWidth">新しい幅。</param>
	/// <param name="newHeight">新しい高さ。</param>
	void OnResize(int newWidth, int newHeight) override;

	/// <summary>
	/// Scene が所有する World を取得する。
	/// </summary>
	/// <returns>変更可能な World。</returns>
	World& GetWorld() override;
	/// <summary>
	/// Scene が所有する World を読み取り専用で取得する。
	/// </summary>
	/// <returns>読み取り専用の World。</returns>
	const World& GetWorld() const override;

private:
	// シーンの寿命に合わせて保持するWorld。
	World world;
	// 各コントローラーが参照する編集中の対戦設定と一覧。
	BattleSetupSession session;
	// 機器選択から対戦開始までの画面進行を調整する。
	BattleSetupFlowController flowController;
	// 前の対戦設定を引き継ぎ、キャラクター選択から開く場合はtrue。
	bool resumeCharacterSelection = false;
};
