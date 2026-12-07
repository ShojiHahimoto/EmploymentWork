#pragma once

#include "Component/Component.h"

struct BattleCameraFollowComponent : public Component
{
	// 更新1回あたりの現在のX移動量。
	float velocityX = 0.0f;

	// X方向の残り距離から目標速度を求める倍率。
	float followPower = 0.12f;

	// 更新1回で追従できるX移動量の上限。
	float maxSpeed = 0.55f;

	// 加速時に更新1回で速度を変える量。
	float acceleration = 0.045f;

	// 停止・方向転換に向け、更新1回で速度を落とす量。
	float deceleration = 0.075f;

	// カメラを目標位置に揃える際の距離のしきい値。
	float snapDistance = 0.01f;

	// 停止判定に使う速度のしきい値。
	float stopSpeed = 0.005f;
};
