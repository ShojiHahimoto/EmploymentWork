#include "Controller/ResultNavigationController.h"

#include "Input/InputSystem.h"
#include "Input/InputTypes.h"
#include "Input/UIInputSystem.h"
#include "Manager/SceneManager.h"
#include "Scene/TitleScene.h"
#include "Core/Application.h"
#include "Core/Debugger.h"

#include <memory>

ResultNavigationController::ResultNavigationController(BattleResult battleResult)
	: result(battleResult)
{
}

void ResultNavigationController::Enter()
{
	// 対戦用入力からUI用入力に切り替え、入場時点の結果を記録する。
	Input::InputSystem::SetActionMap(Input::InputActionMapId::UI);
	DebugLog("[ResultScene] Enter. BattleResult=", static_cast<int>(result));
}

void ResultNavigationController::Update(bool returnRequestedByView)
{
	// 画面ボタン、決定・キャンセル、フォーカス保持中の右クリックを戻る要求として扱う。
	const auto& frame = GameUI::UIInputSystem::GetFrame();
	if (returnRequestedByView || WasReturnTriggered() || (frame.rightPointerPressed && !frame.focusLost))
	{
		RequestTitleScene();
	}
}

bool ResultNavigationController::WasReturnTriggered() const
{
	// 各プレイヤー枠を調べ、一つでも決定かキャンセルの押下開始があれば成立とする。
	for (int playerIndex = 0; playerIndex < Input::MaxPlayers; ++playerIndex)
	{
		if (Input::InputSystem::GetActionState(playerIndex, Input::InputActionId::Submit).trigger ||
			Input::InputSystem::GetActionState(playerIndex, Input::InputActionId::Cancel).trigger)
		{
			return true;
		}
	}

	return false;
}

void ResultNavigationController::RequestTitleScene()
{
	SceneManager::GetInstance().RequestChangeScene(
		std::make_unique<TitleScene>(
			static_cast<int>(Application::GetWidth()),
			static_cast<int>(Application::GetHeight())));
}
