#pragma once

#include "Controller/ResultNavigationController.h"
#include "Controller/ResultPresentationController.h"
#include "Scene/Scene.h"
#include "Core/World.h"

class ResultScene : public Scene
{
public:
	/// <summary>
	/// World と結果表示コントローラーをバトル結果で初期化する。
	/// </summary>
	/// <param name="initialWidth">初期ウィンドウ幅。</param>
	/// <param name="initialHeight">初期ウィンドウ高さ。</param>
	/// <param name="result">BattleScene が確定した勝敗結果。</param>
	ResultScene(int initialWidth, int initialHeight, BattleResult result);
	~ResultScene() override = default;

	/// <summary>
	/// リザルト入力と遷移Controllerを開始する。
	/// </summary>
	void Enter() override;
	/// <summary>
	/// Scene が所有する World を破棄して終了する。
	/// </summary>
	void Exit() override;
	/// <summary>
	/// 遷移Controllerへ表示側のボタン要求を渡して更新する。
	/// </summary>
	void Update() override;
	/// <summary>
	/// 結果表示Controllerへ描画を委譲する。
	/// </summary>
	/// <param name="renderer">Scene共通の描画先。この画面ではImGui側へ描画する。</param>
	void Draw(Renderer& renderer) override;
	/// <summary>
	/// 結果表示Controllerへ新しい画面サイズを通知する。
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
	// Sceneインターフェースが公開する、この画面のWorld。
	World world;
	// 結果表示と画面ボタンの要求を管理する。
	ResultPresentationController presentationController;
	// 戻る入力を処理し、タイトルへの遷移を予約する。
	ResultNavigationController navigationController;
};
