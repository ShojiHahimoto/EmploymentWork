#include "Controller/ResultPresentationController.h"

#include "ThirdParty/imgui-docking/imgui.h"

namespace
{
/// <summary>
/// BattleResult を画面表示用の文字列へ変換する。
/// </summary>
/// <param name="result">表示する勝敗結果。</param>
/// <returns>結果を表す短い文字列。</returns>
const char* GetResultText(BattleResult result)
{
	switch (result)
	{
	case BattleResult::Player1Win: return "Player 1 Win";
	case BattleResult::Player2Win: return "Player 2 Win";
	case BattleResult::Draw: return "Draw";
	case BattleResult::None:
	default: return "Result";
	}
}
}

ResultPresentationController::ResultPresentationController(BattleResult battleResult, int initialWidth, int initialHeight)
	: result(battleResult)
	, width(initialWidth)
	, height(initialHeight)
{
}

void ResultPresentationController::Draw()
{
	// 固定サイズの結果ウィンドウを、記録済みの画面寸法に合わせて中央配置する。
	const ImVec2 windowSize(360.0f, 170.0f);
	const ImVec2 windowPos(
		(static_cast<float>(width) - windowSize.x) * 0.5f,
		(static_cast<float>(height) - windowSize.y) * 0.5f);

	ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(windowSize, ImGuiCond_Always);

	constexpr ImGuiWindowFlags windowFlags =
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoSavedSettings;

	// 勝敗結果を表示し、復帰ボタンが押されたら更新側へ渡す要求を記録する。
	if (ImGui::Begin("Result", nullptr, windowFlags))
	{
		ImGui::TextUnformatted("Battle Result");
		ImGui::Separator();
		ImGui::TextUnformatted(GetResultText(result));
		ImGui::Spacing();

		if (ImGui::Button("Back To Title", ImVec2(-1.0f, 42.0f)))
		{
			returnRequested = true;
		}
	}
	ImGui::End();
}

void ResultPresentationController::OnResize(int newWidth, int newHeight)
{
	// 有効な画面寸法が通知されたときだけ、中央配置の基準を差し替える。
	if (newWidth <= 0 || newHeight <= 0)
	{
		return;
	}

	width = newWidth;
	height = newHeight;
}

bool ResultPresentationController::ConsumeReturnRequest()
{
	// 保留中の要求を返すと同時に消去し、次の更新で再処理しないようにする。
	const bool requested = returnRequested;
	returnRequested = false;
	return requested;
}
