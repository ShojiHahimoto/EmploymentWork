#include "Controller/TitleMenuController.h"
#include "Input/InputSystem.h"
#include "Input/UIInputSystem.h"
#include "Core/Renderer.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace
{
	struct MenuItem
	{
		// クリック判定に使うID。
		const char* id;
		// 画面に表示する名前。
		const wchar_t* label;
		// 選択が確定したときに発行する遷移要求。
		TitleMenuCommand command;
	};

	constexpr MenuItem MenuItems[] = {
		{"training", L"トレーニング", TitleMenuCommand::StartTrainingSetup},
		{"battle", L"バトル", TitleMenuCommand::StartBattleSetup},
		{"customize", L"カスタマイズ", TitleMenuCommand::OpenCustomize},
	};
	constexpr int MenuCount = static_cast<int>(std::size(MenuItems));
}

TitleMenuController::TitleMenuController(int initialWidth, int initialHeight)
	: width(initialWidth), height(initialHeight) {}

void TitleMenuController::Enter()
{
	// バトルを初期選択にし、前回の操作履歴と未消費の要求を消去する。
	inputRoot = {};
	selectedIndex = 1;
	previousDirection = 0;
	submitArmed = previousSubmitDown = pointerArmed = false;
	pendingCommand = TitleMenuCommand::None;
	BuildDrawCommands();
}

void TitleMenuController::Update()
{
	// UIマップは全パッドとキーボードをPlayer0へ集約済み。対戦割り当ては変えない。
	const auto& move = Input::InputSystem::GetActionState(0, Input::InputActionId::Move);
	const auto& submit = Input::InputSystem::GetActionState(0, Input::InputActionId::Submit);
	UpdateInput(GameUI::UIInputSystem::GetFrame(), move.value.axis.x, submit.press);
}

void TitleMenuController::UpdateInput(const GameUI::InputFrame& input, float horizontal, bool submitDown)
{
	const int previousSelection = selectedIndex;
	GameUI::InputFrame pointerInput = input;
	// 決定と左右選択をRootと二重実行しない。Rootにはマウス捕捉だけを委託する。
	pointerInput.focusMove = 0;
	pointerInput.activatePressed = false;
	pointerInput.keysPressed.fill(false);
	if (!input.pointerDown) pointerArmed = true;
	if (!pointerArmed) pointerInput.pointerPressed = pointerInput.pointerReleased = false;
	inputRoot.BeginFrame({0, 0, width, height}, pointerInput);
	for (int index = 0; index < MenuCount; ++index)
	{
		inputRoot.AddButton(MenuItems[index].id, GetButtonBounds(index));
	}
	inputRoot.EndFrame();

	// フォーカスを失ったら入力捕捉を解除し、押し直しを待つ。
	if (input.focusLost)
	{
		submitArmed = pointerArmed = false;
		previousDirection = 0;
		previousSubmitDown = submitDown;
		return;
	}
	// 静止カーソルはパッドの選択を奪わない。
	if (input.pointerDelta.x || input.pointerDelta.y || pointerInput.pointerPressed)
	{
		for (int index = 0; index < MenuCount; ++index)
		{
			if (GetButtonBounds(index).Contains(input.pointerPosition))
			{
				selectedIndex = index;
				break;
			}
		}
	}

	// 左右入力で隣を選び、先頭と末尾では止める。
	const int direction = horizontal > 0.5f ? 1 : horizontal < -0.5f ? -1 : 0;
	if (direction && direction != previousDirection)
	{
		selectedIndex = std::clamp(selectedIndex + direction, 0, MenuCount - 1);
	}
	previousDirection = direction;
	// 方向入力がない場合は、UIのフォーカス移動入力で項目を巡回する。
	if (!direction && input.focusMove)
	{
		selectedIndex = (selectedIndex + (input.focusMove > 0 ? 1 : MenuCount - 1)) % MenuCount;
	}
	// 決定ボタンは一度離してから押し直したときに受け付ける。Enterは押下イベントを使う。
	if (!submitDown) submitArmed = true;
	const bool submit = (submitArmed && submitDown && !previousSubmitDown)
		|| input.keysPressed[static_cast<size_t>(GameUI::Key::Enter)];
	previousSubmitDown = submitDown;
	// 同フレームにクリックと決定があっても遷移要求は一つだけ。
	bool clicked = false;
	for (int index = 0; index < MenuCount; ++index)
	{
		if (inputRoot.WasActivated(MenuItems[index].id))
		{
			selectedIndex = index;
			clicked = true;
			break;
		}
	}

	// 確定操作を保留し、選択が変わったときだけ描画内容を更新する。
	if (clicked || submit)
	{
		pendingCommand = MenuItems[selectedIndex].command;
	}
	if (previousSelection != selectedIndex)
	{
		BuildDrawCommands();
	}
}

GameUI::Rect TitleMenuController::MapRect(const GameUI::Rect& reference) const
{
	// 基準画面全体が収まる倍率を選び、余った幅・高さを両側に振り分ける。
	const float scale = std::min(width / 1672.0f, height / 941.0f);
	const float x = (width - 1672 * scale) * 0.5f, y = (height - 941 * scale) * 0.5f;
	return {static_cast<int>(std::lround(x + reference.left * scale)), static_cast<int>(std::lround(y + reference.top * scale)),
		static_cast<int>(std::lround(x + reference.right * scale)), static_cast<int>(std::lround(y + reference.bottom * scale))};
}

GameUI::Rect TitleMenuController::GetButtonBounds(int index) const
{
	const auto image = GetButtonImageRect(index);
	return MapRect({image.left + 22, image.top + 39, image.right - 23, image.bottom - 43});
}

GameUI::Rect TitleMenuController::GetButtonImageRect(int index) const
{
	constexpr int buttonWidth = 480;
	constexpr int gap = 36;
	constexpr int startX = (1672 - (buttonWidth * MenuCount + gap * (MenuCount - 1))) / 2;
	const int x = startX + (buttonWidth + gap) * index;
	return {x, 751, x + buttonWidth, 911};
}

void TitleMenuController::BuildDrawCommands()
{
	drawCommands.clear();
	// 背景の3D展示とは別に、タイトルロゴの描画要求を作る。
	GameUI::DrawCommand logo;
	logo.type = GameUI::DrawCommandType::Image;
	logo.bounds = MapRect({190, -70, 1480, 360}).ToNativeRect();
	logo.imageId = "title_v2_logo";
	drawCommands.push_back(logo);

	// 各ボタンの背景画像と文字を、現在の選択状態に合わせて作る。
	for (int i = 0; i < MenuCount; ++i)
	{
		GameUI::DrawCommand background;
		background.type = GameUI::DrawCommandType::Image;
		background.bounds = MapRect(GetButtonImageRect(i)).ToNativeRect();
		background.imageId = selectedIndex == i ? "title_v2_selected" : "title_v2_normal";
		drawCommands.push_back(background);
		GameUI::DrawCommand label;
		label.type = GameUI::DrawCommandType::Text;
		label.bounds = GetButtonBounds(i).Inset(20, 8).ToNativeRect();
		label.text = MenuItems[i].label;
		label.bold = true;
		label.fontSize = 36.0f;
		// 文字が収まらない画面のみ実測幅に合わせる。
		const float measured = GameUI::UIRenderer::MeasureText(label.text, label.fontSize, true);
		const float available = static_cast<float>(label.bounds.right - label.bounds.left);
		if (measured > available && measured > 0) label.fontSize *= std::max(0.0f, available) / measured;
		label.horizontalAlignment = GameUI::TextHorizontalAlignment::Center;
		label.color = selectedIndex == i ? DirectX::SimpleMath::Color(1, 1, 1, 1) : DirectX::SimpleMath::Color(0.04f, 0.04f, 0.04f, 1);
		drawCommands.push_back(label);
	}
}

void TitleMenuController::Draw(Renderer& renderer)
{
	GameUI::UIRenderer::Draw(renderer, drawCommands);
}

void TitleMenuController::OnResize(int newWidth, int newHeight)
{
	if (newWidth <= 0 || newHeight <= 0) return;
	width = newWidth;
	height = newHeight;
	BuildDrawCommands();
}

TitleMenuCommand TitleMenuController::ConsumeCommand()
{
	// 要求を取り出したフレームで消去し、次の更新への持ち越しを防ぐ。
	const auto command = pendingCommand;
	pendingCommand = TitleMenuCommand::None;
	return command;
}
