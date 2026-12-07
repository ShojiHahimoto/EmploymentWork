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

void TitleNavigationController::Enter()
{
	// UI用の入力へ切り替え、ショートカットの押下履歴を初期化する。
	Input::InputSystem::SetActionMap(Input::InputActionMapId::UI);
	customizeKeyPressedLastFrame = false;
	battleShortcutKeyPressedLastFrame = false;
}

void TitleNavigationController::Update(TitleMenuCommand menuCommand)
{
	// カスタマイズの要求を優先し、同じフレームの遷移を一つに絞る。
	if (WasCustomizeTriggered() || menuCommand == TitleMenuCommand::OpenCustomize)
	{
		RequestCustomizeScene();
		return;
	}

#if defined(_DEBUG)
	// デバッグ時のBキーはセットアップを飛ばしてトレーニングへ進む。
	if (WasBattleShortcutTriggered())
	{
		RequestTrainingScene();
		return;
	}
#endif

	// 通常のメニュー操作では、選択した対戦種別をセットアップに渡す。
	if (menuCommand == TitleMenuCommand::StartTrainingSetup || menuCommand == TitleMenuCommand::StartBattleSetup)
	{
		RequestBattleSetupScene(menuCommand == TitleMenuCommand::StartBattleSetup);
	}
}

bool TitleNavigationController::WasCustomizeTriggered()
{
	// 前フレームからの押下開始を検出し、現在値を次の判定用に残す。
	const bool pressed = (GetAsyncKeyState('P') & 0x8000) != 0;
	const bool triggered = pressed && !customizeKeyPressedLastFrame;
	customizeKeyPressedLastFrame = pressed;
	return triggered;
}

bool TitleNavigationController::WasBattleShortcutTriggered()
{
	// Bキーの押下開始だけを取り出し、長押し中の再要求を防ぐ。
	const bool pressed = (GetAsyncKeyState('B') & 0x8000) != 0;
	const bool triggered = pressed && !battleShortcutKeyPressedLastFrame;
	battleShortcutKeyPressedLastFrame = pressed;
	return triggered;
}

void TitleNavigationController::RequestBattleSetupScene(bool isBattle)
{
	SceneManager::GetInstance().RequestChangeScene(
		std::make_unique<BattleSetupScene>(
			static_cast<int>(Application::GetWidth()),
			static_cast<int>(Application::GetHeight()), isBattle));
}

void TitleNavigationController::RequestCustomizeScene()
{
	SceneManager::GetInstance().RequestChangeScene(
		std::make_unique<CustomizeSelectScene>(
			static_cast<int>(Application::GetWidth()),
			static_cast<int>(Application::GetHeight())));
}

void TitleNavigationController::RequestTrainingScene()
{
	// 既定の対戦設定を使い、デバッグトレーニングの2PをCPUにする。
	auto setup = BattleSetup::CreateDefaultBattleSetupData();
	setup.players[1].cpuControlled = true;

	// セットアップを挟まず、準備した設定でトレーニングを予約する。
	SceneManager::GetInstance().RequestChangeScene(
		std::make_unique<BattleScene>(
			static_cast<int>(Application::GetWidth()),
			static_cast<int>(Application::GetHeight()), setup, false));
}
