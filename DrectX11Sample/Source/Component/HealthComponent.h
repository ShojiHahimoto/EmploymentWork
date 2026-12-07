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
};
