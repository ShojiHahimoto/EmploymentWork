#pragma once

#include "Component/Component.h"

#include <string>

struct ModelComponent : public Component
{
	// メッシュ・骨格・アニメーションを持つ共有モデルリソースの参照キー。
	std::string resourceKey;
};
