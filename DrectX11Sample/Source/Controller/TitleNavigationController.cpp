#include "Controller/TitleNavigationController.h"

#include "Input/InputSystem.h"
#include "Input/InputTypes.h"
#include "Scene/BattleScene.h"
#include "Scene/BattleSetupScene.h"
#include "Scene/CustomizeSelectScene.h"
#include "Manager/SceneManager.h"
#include "Core/Application.h"

#include <Windows.h>

#include <memory>

/// <summary>
/// タイトル画面で使う UI 入力マップを有効にする。
/// </summary>
void TitleNavigationController::Enter()
{
	Input::InputSystem::SetActionMap(Input::InputActionMapId::UI);
	customizeKeyPressedLastFrame = false;
	battleShortcutKeyPressedLastFrame = false;
}

/// <summary>
/// メニューで確定した選択と開発用ショートカットから遷移先を決める。
/// </summary>
/// <param name="menuCommand">メニュー更新側が確定した操作。</param>
void TitleNavigationController::Update(TitleMenuCommand menuCommand)
{
	if (WasCustomizeTriggered() || menuCommand == TitleMenuCommand::OpenCustomize)
	{
		RequestCustomizeScene();
		return;
	}

#if defined(_DEBUG)
	if (WasBattleShortcutTriggered())
	{
		RequestTrainingScene();
		return;
	}
#endif

	if (menuCommand == TitleMenuCommand::StartTrainingSetup || menuCommand == TitleMenuCommand::StartBattleSetup)
	{
		RequestBattleSetupScene(menuCommand == TitleMenuCommand::StartBattleSetup);
	}
}

/// <summary>
/// 技調整画面へ入る P キーの押下開始を検出する。
/// </summary>
/// <returns>P キーが今フレーム押された場合は true。</returns>
bool TitleNavigationController::WasCustomizeTriggered()
{
	const bool pressed = (GetAsyncKeyState('P') & 0x8000) != 0;
	const bool triggered = pressed && !customizeKeyPressedLastFrame;
	customizeKeyPressedLastFrame = pressed;
	return triggered;
}

/// <summary>
/// セットアップを飛ばす開発用 B キーの押下開始を検出する。
/// </summary>
/// <returns>B キーが今フレーム押された場合は true。</returns>
bool TitleNavigationController::WasBattleShortcutTriggered()
{
	const bool pressed = (GetAsyncKeyState('B') & 0x8000) != 0;
	const bool triggered = pressed && !battleShortcutKeyPressedLastFrame;
	battleShortcutKeyPressedLastFrame = pressed;
	return triggered;
}

/// <summary>
/// トレーニングと通常対戦で共有するセットアップへの切り替えを予約する。
/// </summary>
/// <param name="isBattle">通常対戦を選んだ場合はtrue。</param>
void TitleNavigationController::RequestBattleSetupScene(bool isBattle)
{
	SceneManager::GetInstance().RequestChangeScene(
		std::make_unique<BattleSetupScene>(
			static_cast<int>(Application::GetWidth()),
			static_cast<int>(Application::GetHeight()), isBattle));
}

/// <summary>
/// タイトルからカスタマイズ選択シーンへの切り替えを予約する。
/// </summary>
void TitleNavigationController::RequestCustomizeScene()
{
	SceneManager::GetInstance().RequestChangeScene(
		std::make_unique<CustomizeSelectScene>(
			static_cast<int>(Application::GetWidth()),
			static_cast<int>(Application::GetHeight())));
}

/// <summary>
/// デバッグ用にセットアップなしでトレーニングを開始する。
/// </summary>
void TitleNavigationController::RequestTrainingScene()
{
	auto setup = BattleSetup::CreateDefaultBattleSetupData();
	setup.players[1].cpuControlled = true;
	SceneManager::GetInstance().RequestChangeScene(
		std::make_unique<BattleScene>(
			static_cast<int>(Application::GetWidth()),
			static_cast<int>(Application::GetHeight()), setup, false));
}
