#pragma once

#include "Controller/TitleMenuController.h"
#include "Controller/TitleNavigationController.h"
#include "Controller/TitlePresentationController.h"
#include "Scene/Scene.h"
#include "Core/World.h"

class TitleScene : public Scene
{
public:
	/// <summary>
	/// World とタイトル画面の担当コントローラーを初期化する。
	/// </summary>
	/// <param name="initialWidth">初期ウィンドウ幅。</param>
	/// <param name="initialHeight">初期ウィンドウ高さ。</param>
	TitleScene(int initialWidth, int initialHeight);
	~TitleScene() override = default;

	/// <summary>
	/// タイトルの操作、メニュー、キャラクター展示を開始する。
	/// </summary>
	void Enter() override;
	/// <summary>
	/// タイトル表示と演出に必要な素材の事前ロードを要求する。
	/// </summary>
	/// <param name="request">遷移前に準備する素材一覧。</param>
	void DescribeLoad(SceneLoadRequest &request) const override;
	/// <summary>
	/// タイトル Scene の World を破棄して終了する。
	/// </summary>
	void Exit() override;
	/// <summary>
	/// タイトルの操作と演出を更新し、確定した遷移要求を処理する。
	/// </summary>
	void Update() override;
	/// <summary>
	/// タイトルのキャラクター展示とメニューを描画する。
	/// </summary>
	/// <param name="renderer">Scene描画に使う Renderer。</param>
	void Draw(Renderer& renderer) override;
	/// <summary>
	/// 新しい画面サイズをタイトルの描画とメニュー配置に反映する。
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
	// 展示キャラクターを所有するタイトル専用World。
	World world;
	// 展示モデルの再生、カメラ、背景の描画を担当する。
	TitlePresentationController presentationController;
	// 入場時に展示コントローラーへ渡すロード済みの演出設定。
	PreparedTitlePresentation preparedPresentation;
	// 最後に通知された有効な描画幅。単位はピクセル。
	int width = 1;
	// 最後に通知された有効な描画高さ。単位はピクセル。
	int height = 1;
	// メニュー配置、選択状態、確定操作を管理する。
	TitleMenuController menuController;
	// タイトルからのシーン遷移を担当する。
	TitleNavigationController navigationController;
};
