#pragma once

#include "Component/Component.h"

/// <summary>
/// 対戦中のラウンドタイマーを保持するデータ専用 Component。
/// </summary>
struct BattleTimerComponent : public Component
{
	// 固定60fpsで数えたラウンド開始時の制限時間。
	int totalFrames = 99 * 60;

	// 時間切れまでの残りフレーム数。
	int remainingFrames = 99 * 60;

	// trueの間は残り時間を進め、falseの間は現在値を維持する。
	bool isRunning = true;
};
