#pragma once

#include "Component/Component.h"

/// <summary>
/// HPバー表示に必要な割合と表示対象 Player を保持するデータ専用 Component。
/// </summary>
struct HealthGaugeComponent : public Component
{
	// 表示対象の対戦枠。0は1P、1は2P。
	int targetPlayerIndex = 0;

	// 現在HPを最大HPで割った割合。実HPの変化を即時反映する。
	float healthRatio = 1.0f;

	// 被弾演出で残すHPバーの割合。実HPとの差分が被ダメージ分を示す。
	float damageRatio = 1.0f;

	// 現在HPを使った両バーの初期化が済んでいればtrue。
	bool initialized = false;

	// 満タン時のバーの幅。単位はピクセル。
	float maxWidth = 360.0f;
	// バーの高さ。単位はピクセル。
	float height = 24.0f;
	// 画面上端からバー上端までの距離。単位はピクセル。
	float top = 32.0f;
	// 画面の左右端を基準とした横の余白。単位はピクセル。
	float horizontalMargin = 40.0f;
};
