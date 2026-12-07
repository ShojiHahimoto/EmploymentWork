#include "Scene/BattleSetupScene.h"

#include "Manager/SceneLoadRequest.h"

BattleSetupScene::BattleSetupScene(int initialWidth, int initialHeight, bool isBattle)
	: flowController(session, initialWidth, initialHeight, isBattle)
{
}

BattleSetupScene::BattleSetupScene(int initialWidth, int initialHeight, const BattleSetup::BattleSetupData& previousMatch, bool isBattle)
	: BattleSetupScene(initialWidth, initialHeight, isBattle)
{
	session.setupData = previousMatch;
	resumeCharacterSelection = true;
}

void BattleSetupScene::Enter()
{
	flowController.Enter(saveWorker, resumeCharacterSelection);
}

void BattleSetupScene::DescribeLoad(SceneLoadRequest &request) const
{
	// セットアップで共用するBGMと画面部品を先読み対象にする。
	request.bgmId = "BGM/BGM_BattleSetUp_02_maou";
	request.uiImageIds = {"header_accent", "back", "panel", "battle_panel", "button", "button_primary",
		"badge_a", "badge_b", "badge_x", "badge_y", "battle_keyboard", "battle_gamepad",
		"battle_tab_left", "battle_tab_right", "battle_surface", "battle_roster_button"};
	request.prepareScene = []
	{
		// ワーカーでは一時セッションを使い、現在のシーンを変更せずに選択用一覧を作る。
		BattleSetupSession prepared;
		BattleSetupCharacterSelectionController(prepared).RefreshCharacterSlotSummaries();
		BattleSetupInputConfigController(prepared).RefreshInputConfigSummaries();

		PreparedSceneLoad result;
		result.apply = [prepared = std::move(prepared)](Scene &scene) mutable
		{
			// メイン側で一覧だけを移し、前の対戦から引き継いだ設定は維持する。
			auto &session = static_cast<BattleSetupScene &>(scene).session;
			session.characterSlotSummaries = std::move(prepared.characterSlotSummaries);
			session.keyboardInputConfigs = std::move(prepared.keyboardInputConfigs);
			session.gamepadInputConfigs = std::move(prepared.gamepadInputConfigs);
		};

		return result;
	};
}

void BattleSetupScene::Exit()
{
	// コントローラーの終了後に、シーン所有のWorldを空にする。
	flowController.Exit();
	world.Clear();
}

void BattleSetupScene::Update()
{
	flowController.Update();
}

void BattleSetupScene::Draw(Renderer& renderer)
{
	flowController.Draw(renderer);
}

void BattleSetupScene::OnResize(int newWidth, int newHeight)
{
	flowController.OnResize(newWidth, newHeight);
}

World& BattleSetupScene::GetWorld()
{
	return world;
}

const World& BattleSetupScene::GetWorld() const
{
	return world;
}
