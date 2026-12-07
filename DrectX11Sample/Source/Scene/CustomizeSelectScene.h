#pragma once

#include "Controller/CustomizeFlowController.h"
#include "Scene/Scene.h"
#include "Core/World.h"

class CustomizeSelectScene : public Scene
{
  public:
	CustomizeSelectScene(int initialWidth, int initialHeight,
		CustomizeMode initialMode = CustomizeMode::MainMenu,
		CustomizeAttackCategory category = CustomizeAttackCategory::Ground);
	~CustomizeSelectScene() override = default;

	/// <summary>共通ロードワーカーを選択画面へ渡し、入場時の一覧読み込みに使えるようにする。</summary>
	void Enter() override;
	/// <summary>選択メニューが使用する画像を要求する。</summary>
	/// <param name="request">シーン入場前のロード要求。</param>
	void DescribeLoad(SceneLoadRequest &request) const override;
	void Exit() override;
	void Update() override;
	void Draw(Renderer &renderer) override;
	void OnResize(int newWidth, int newHeight) override;

	World &GetWorld() override;
	const World &GetWorld() const override;

  private:
	World world;
	CustomizeFlowController flowController;
};
