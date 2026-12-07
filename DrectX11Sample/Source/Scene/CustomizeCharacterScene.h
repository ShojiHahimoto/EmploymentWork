#pragma once

#include "Controller/CustomizeCharacterFlowController.h"
#include "Core/World.h"
#include "Scene/Scene.h"

class CustomizeCharacterScene : public Scene
{
  public:
	/// <summary>編集対象と初期画面サイズを保持する。</summary>
	/// <param name="initialWidth">初期画面幅。</param>
	/// <param name="initialHeight">初期画面高さ。</param>
	/// <param name="slotIndex">編集するキャラクタースロット番号。</param>
	CustomizeCharacterScene(int initialWidth, int initialHeight, int slotIndex);

	/// <summary>準備済みデータで編集UIとプレビューを開始する。</summary>
	void Enter() override;
	/// <summary>編集下書き、作成済み技とその再生素材を遷移前に準備する。</summary>
	/// <param name="request">ロードワーカーへ渡す要求。</param>
	void DescribeLoad(SceneLoadRequest &request) const override;
	void Exit() override;
	void Update() override;
	void Draw(Renderer &renderer) override;
	void OnResize(int width, int height) override;

	World &GetWorld() override;
	const World &GetWorld() const override;

  private:
	World world;
	CustomizeCharacterFlowController flow;
	int slotIndex;
};
