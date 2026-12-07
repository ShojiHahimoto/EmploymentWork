#include "Scene/ResultScene.h"

ResultScene::ResultScene(int initialWidth, int initialHeight, BattleResult result)
	: presentationController(result, initialWidth, initialHeight)
	, navigationController(result)
{
}

void ResultScene::Enter()
{
	navigationController.Enter();
}

void ResultScene::Exit()
{
	world.Clear();
}

void ResultScene::Update()
{
	// 描画側で記録した操作を一度だけ取り出し、遷移判定に渡す。
	navigationController.Update(presentationController.ConsumeReturnRequest());
}

void ResultScene::Draw(Renderer& renderer)
{
	// 結果表示はImGuiを使うプレゼンテーション側へ委譲する。
	(void)renderer;
	presentationController.Draw();
}

void ResultScene::OnResize(int newWidth, int newHeight)
{
	presentationController.OnResize(newWidth, newHeight);
}

World& ResultScene::GetWorld()
{
	return world;
}

const World& ResultScene::GetWorld() const
{
	return world;
}
