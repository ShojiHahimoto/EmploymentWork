#pragma once

#include "Component/Component.h"

/// <summary>
/// 対戦中の体力を保持するデータ専用 Component。
/// </summary>
struct HealthComponent : public Component
{
	// 生成時にキャラクターデータから取得する最大HP。
	int maxHp = 100;

	// ダメージ確定時に更新され、勝敗判定に使う現在HP。
	int currentHp = 100;

	// 現在の連続ダメージを受け始める直前のHP。
	int damageGroupStartHp = 100;

	// 被弾硬直が続いている間に成立した打撃数。
	int comboHits = 0;

	// HUDに最後に公開した2以上の打撃数。
	int displayComboHits = 0;

	// コンボ終了後に数字を保持・フェードする残りフレーム数。
	int comboDisplayFrames = 0;
};
