#pragma once

#include "Controller/CustomizeAttackFlowController.h"
#include "Scene/Scene.h"
#include "Core/World.h"

class CustomizeAttackScene : public Scene
{
  public:
	CustomizeAttackScene(int initialWidth, int initialHeight, CustomizeAttackTarget target);
	~CustomizeAttackScene() override = default;

	/// <summary>準備済みの下書きを使って編集画面を初期化し、画面内の読み込み・保存に使うワーカーを渡す。</summary>
	void Enter() override;
	/// <summary>編集プレビュー用の共通プレイヤーモデルを要求する。</summary>
	/// <param name="request">遷移前に準備する素材一覧。</param>
	void DescribeLoad(SceneLoadRequest &request) const override;
	void Exit() override;
	void Update() override;
	void Draw(Renderer &renderer) override;
	void OnResize(int newWidth, int newHeight) override;

	World &GetWorld() override;
	const World &GetWorld() const override;

  private:
	World world;
	CustomizeAttackFlowController flowController;
};
