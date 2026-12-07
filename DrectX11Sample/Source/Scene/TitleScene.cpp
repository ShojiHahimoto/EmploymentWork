#include "Scene/TitleScene.h"

#include "Manager/SceneLoadRequest.h"
#include "Data/BattleSetupData.h"
#include "Resource/ModelResource.h"

TitleScene::TitleScene(int initialWidth, int initialHeight)
	: menuController(initialWidth, initialHeight)
{
	width = initialWidth;
	height = initialHeight;
}

void TitleScene::DescribeLoad(SceneLoadRequest &request) const
{
	// タイトルで共通に使う音楽、UI、展示キャラクターの素材を登録する。
	request.bgmId = "BGM/BGM_Title_03_maou";
	request.uiImageIds = {"title_v2_logo", "title_v2_normal", "title_v2_selected"};
	request.models.push_back({PlayerModelKey, "assets/model/Player_01/Player_01_SurfaceAtlas.fbx", true});
	request.motionIds.emplace_back("Common/Idle");
	request.motionIds.emplace_back("Common/JumpLoop");
	request.characterFolders.push_back(BattleSetup::BuildCharacterFolderPath(0));

	// 演出設定を先に読み、設定から判明した技モーションを追加のロード対象にする。
	request.prepareScene = []
	{
		PreparedSceneLoad result;
		auto presentation = TitlePresentationController::Prepare();
		for (const auto &attack : presentation.attacks)
		{
			result.motionIds.push_back(attack.motionDataId);
		}

		// 準備済み設定はロード結果の適用時にタイトルへ引き渡す。
		result.apply = [presentation = std::move(presentation)](Scene &scene) mutable
		{
			static_cast<TitleScene &>(scene).preparedPresentation = std::move(presentation);
		};

		return result;
	};
}

void TitleScene::Enter()
{
	// タイトル用の操作とメニューを有効にしてから、準備済みデータで展示を開始する。
	navigationController.Enter();
	menuController.Enter();
	presentationController.Enter(world, preparedPresentation,
								 FindSceneCharacter(BattleSetup::BuildCharacterFolderPath(0)));
}

void TitleScene::Exit()
{
	world.Clear();
}

void TitleScene::Update()
{
	// メニュー操作と背景演出を進め、確定した操作を遷移担当へ渡す。
	menuController.Update();
	presentationController.Update(world);
	navigationController.Update(menuController.ConsumeCommand());
}

void TitleScene::Draw(Renderer& renderer)
{
	// 展示モデルと部屋を描き、その手前にメニューを重ねる。
	presentationController.Draw(world, renderer, width, height);
	menuController.Draw(renderer);
}

void TitleScene::OnResize(int newWidth, int newHeight)
{
	// 3D描画には最後の有効な寸法を保持し、メニューへはリサイズ通知を渡す。
	if (newWidth > 0 && newHeight > 0) { width = newWidth; height = newHeight; }
	menuController.OnResize(newWidth, newHeight);
}

World& TitleScene::GetWorld()
{
	return world;
}

const World& TitleScene::GetWorld() const
{
	return world;
}
