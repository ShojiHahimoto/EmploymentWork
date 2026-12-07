#include "System/BattleResultSystem.h"

#include "Component/BattleTimerComponent.h"
#include "Component/HealthComponent.h"
#include "Core/GameObject.h"
#include "Core/World.h"
#include "Data/JsonValue.h"
#include "Data/BattleSetupData.h"
#include "Core/Application.h"
#include "Input/InputSystem.h"

#include <algorithm>
#include <fstream>
#include <iterator>

namespace
{
	/// <summary>
	/// World 内のラウンドタイマー Component を 1 つ取得する。
	/// </summary>
	/// <param name="world">検索対象の World。</param>
	/// <returns>見つかった BattleTimerComponent。存在しない場合は nullptr。</returns>
	BattleTimerComponent* FindBattleTimer(World& world)
	{
		for (GameObject& object : world.GetGameObjects())
		{
			if (BattleTimerComponent* timer = world.GetComponent<BattleTimerComponent>(object.id))
			{
				return timer;
			}
		}

		return nullptr;
	}

	/// <summary>
	/// 両プレイヤーの現在 HP を比較して勝敗を決める。
	/// </summary>
	/// <param name="world">BattlePlayerId と HealthComponent を保持する World。</param>
	/// <returns>HP から決まる勝敗。Health が不足している場合は None。</returns>
	BattleResult DecideResultByHealth(const World& world)
	{
		const GameObjectId player1Id = world.GetBattlePlayerId(0);
		const GameObjectId player2Id = world.GetBattlePlayerId(1);
		const HealthComponent* player1Health = world.GetComponent<HealthComponent>(player1Id);
		const HealthComponent* player2Health = world.GetComponent<HealthComponent>(player2Id);
		if (!player1Health || !player2Health)
		{
			return BattleResult::None;
		}

		if (player1Health->currentHp == player2Health->currentHp)
		{
			return BattleResult::Draw;
		}

		return player1Health->currentHp > player2Health->currentHp
			? BattleResult::Player1Win
			: BattleResult::Player2Win;
	}
}

BattleRoundTiming BattleResultSystem::LoadTiming()
{
	BattleRoundTiming timing;
	// 既定の演出時間を用意して、上書き用のJSONを読み込む。
	std::ifstream file("assets/BattleConfig/RoundTiming.json", std::ios::binary);
	std::string content{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
	if (content.starts_with("\xEF\xBB\xBF"))
	{
		content.erase(0, 3);
	}

	JsonValue root;
	std::string error;
	if (!JsonParser::Parse(content, root, error))
	{
		return timing;
	}

	// 許容範囲内のフレーム数だけ採用し、キーがない項目は既定値を使う。
	const auto read = [&root](const char* key, int fallback)
	{
		const auto* value = root.Find(key);
		const double frames = value ? value->AsNumber(fallback) : fallback;
		return frames >= 0 && frames <= 36000 ? static_cast<int>(frames) : fallback;
	};

	timing.roundIntroDelayFrames = read("roundIntroDelayFrames", timing.roundIntroDelayFrames);
	timing.roundDisplayFrames = read("roundDisplayFrames", timing.roundDisplayFrames);
	timing.roundToFightFrames = read("roundToFightFrames", timing.roundToFightFrames);
	timing.fightDisplayFrames = read("fightDisplayFrames", timing.fightDisplayFrames);
	timing.fightToControlFrames = read("fightToControlFrames", timing.fightToControlFrames);
	timing.roundEndDisplayDelayFrames = read("roundEndDisplayDelayFrames", timing.roundEndDisplayDelayFrames);
	timing.roundEndDisplayFrames = read("roundEndDisplayFrames", timing.roundEndDisplayFrames);
	timing.roundEndAfterDisplayFrames = read("roundEndAfterDisplayFrames", timing.roundEndAfterDisplayFrames);
	timing.releaseToVictoryFrames = read("releaseToVictoryFrames", timing.releaseToVictoryFrames);
	timing.victoryMotionFrames = read("victoryMotionFrames", timing.victoryMotionFrames);
	timing.matchResultDisplayFrames = read("matchResultDisplayFrames", timing.matchResultDisplayFrames);
	timing.doubleKnockoutDownFrames = read("doubleKnockoutDownFrames", timing.doubleKnockoutDownFrames);
	timing.fadeOutFrames = read("fadeOutFrames", timing.fadeOutFrames);
	timing.fadeInFrames = read("fadeInFrames", timing.fadeInFrames);
	return timing;
}

void BattleResultSystem::UpdateMenu(const BattleSetup::BattleSetupData& setup, BattleResultMenu& menu)
{
	// 人間の対戦枠だけを調べ、各枠の決定状態と遷移先を集約する。
	bool allConfirmed = true;
	BattleResultChoice choice = BattleResultChoice::None;
	const bool foreground = GetForegroundWindow() == Application::GetWindow();
	for (size_t side = 0; side < menu.players.size(); ++side)
	{
		const auto& player = setup.players[side];
		if (player.cpuControlled)
		{
			continue;
		}

		// 対戦で割り当てたデバイスから、上下・決定・キャンセルの現在値を取得する。
		auto& selection = menu.players[side];
		const int gamepad = player.device.kind == BattleSetup::InputDeviceKind::Keyboard
			? -1 : player.device.gamepadIndex;
		const auto input = Input::InputSystem::ReadDeviceUIActions(gamepad);
		const auto axis = input.actions[static_cast<size_t>(Input::InputActionId::Move)].value.axis;
		const float threshold = Input::InputSystem::GetSettings().buttonThreshold;
		const std::array current{axis.y > 0.5f, axis.y < -0.5f,
			input.actions[static_cast<size_t>(Input::InputActionId::Submit)].value.IsActive(threshold),
			input.actions[static_cast<size_t>(Input::InputActionId::Cancel)].value.IsActive(threshold)};

		// 前面復帰直後は現在値の記録だけ行い、比較できる状態で押下開始を処理する。
		if (menu.inputPrimed && foreground)
		{
			if (current[3] && !selection.previous[3])
			{
				selection.confirmed = false;
			}
			else if (!selection.confirmed)
			{
				const int direction = static_cast<int>(current[1] && !selection.previous[1])
					- static_cast<int>(current[0] && !selection.previous[0]);
				selection.cursor = std::clamp(selection.cursor + direction, 0, 2);
				selection.confirmed = current[2] && !selection.previous[2];
			}
		}

		// 次回用に押下状態を保存し、決定済みの中から優先度が最も高い遷移先を選ぶ。
		selection.previous = current;
		allConfirmed &= selection.confirmed;
		if (selection.confirmed)
		{
			choice = std::max(choice, static_cast<BattleResultChoice>(selection.cursor));
		}
	}

	menu.inputPrimed = foreground;
	// 人間側すべての決定が揃ったフレームに限り、集約した選択を遷移先として記録する。
	if (allConfirmed)
	{
		menu.choice = choice;
	}
}

void BattleResultSystem::BeginRound(World& world, BattleRoundState& round, int introFrames)
{
	// 前の決着理由を消し、開始待ちがなければタイマーを即時に動かす。
	round.endReason = RoundEndReason::None;
	round.waitFrames = introFrames;
	FindBattleTimer(world)->isRunning = introFrames == 0;
}

void BattleResultSystem::AdvanceWait(World& world, BattleRoundState& round)
{
	// 開始待ちの終了時にカウントを許可する。決着後の待機では停止を維持する。
	if (round.waitFrames > 0)
	{
		--round.waitFrames;
	}

	if (round.waitFrames == 0 && round.endReason == RoundEndReason::None)
	{
		FindBattleTimer(world)->isRunning = true;
	}
}

BattleResult BattleResultSystem::GetMatchResult(const BattleRoundState& round)
{
	// 同時に規定点へ到達した場合を先に調べ、片側だけならその勝利とする。
	if (round.points[0] >= 2 && round.points[1] >= 2)
	{
		return BattleResult::Draw;
	}
	if (round.points[0] >= 2)
	{
		return BattleResult::Player1Win;
	}
	if (round.points[1] >= 2)
	{
		return BattleResult::Player2Win;
	}

	return BattleResult::None;
}

void BattleResultSystem::Update(World& world, BattleRoundState& round)
{
	if (world.HasBattleResult())
	{
		return;
	}

	// 同じフレームで KO とタイムアップが重なった場合は、先にダメージ結果を優先する。
	if (ResolveKnockOut(world))
	{
		round.endReason = world.GetBattleResult() == BattleResult::Draw
			? RoundEndReason::DoubleKnockOut : RoundEndReason::KnockOut;
	}
	else if (UpdateTimerAndResolveTimeUp(world))
	{
		round.endReason = RoundEndReason::TimeOver;
	}
	else
	{
		return;
	}

	// 決着したフレームだけ得点を加え、引き分けなら両枠に付与する。
	const auto result = world.GetBattleResult();
	if (result == BattleResult::Draw || result == BattleResult::Player1Win)
	{
		++round.points[0];
	}
	if (result == BattleResult::Draw || result == BattleResult::Player2Win)
	{
		++round.points[1];
	}

	// 決着した時点の残り時間を固定する。
	FindBattleTimer(world)->isRunning = false;
}

bool BattleResultSystem::ResolveKnockOut(World& world)
{
	const GameObjectId player1Id = world.GetBattlePlayerId(0);
	const GameObjectId player2Id = world.GetBattlePlayerId(1);
	const HealthComponent* player1Health = world.GetComponent<HealthComponent>(player1Id);
	const HealthComponent* player2Health = world.GetComponent<HealthComponent>(player2Id);
	if (!player1Health || !player2Health)
	{
		return false;
	}

	// HPが尽きた枠を調べ、両者なら引き分け、片側なら相手の勝利として確定する。
	const bool player1Defeated = player1Health->currentHp <= 0;
	const bool player2Defeated = player2Health->currentHp <= 0;
	if (!player1Defeated && !player2Defeated)
	{
		return false;
	}

	if (player1Defeated && player2Defeated)
	{
		world.SetBattleResult(BattleResult::Draw);
	}
	else if (player1Defeated)
	{
		world.SetBattleResult(BattleResult::Player2Win);
	}
	else
	{
		world.SetBattleResult(BattleResult::Player1Win);
	}

	return true;
}

bool BattleResultSystem::UpdateTimerAndResolveTimeUp(World& world)
{
	BattleTimerComponent* timer = FindBattleTimer(world);
	if (!timer || !timer->isRunning)
	{
		return false;
	}

	// 稼働中のタイマーを1フレーム進め、0に達した時点のHPで結果を出す。
	timer->remainingFrames = std::max(0, timer->remainingFrames - 1);
	if (timer->remainingFrames > 0)
	{
		return false;
	}

	const BattleResult result = DecideResultByHealth(world);
	if (result == BattleResult::None)
	{
		return false;
	}

	world.SetBattleResult(result);
	return true;
}
