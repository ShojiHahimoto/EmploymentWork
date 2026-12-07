#pragma once

#include "Component/Component.h"
#include <SimpleMath.h>

struct VelocityComponent : public Component
{
	// 固定60fpsの更新1回で、各軸の座標に加える移動量。
	DirectX::SimpleMath::Vector3 velocity = DirectX::SimpleMath::Vector3::Zero;
};
