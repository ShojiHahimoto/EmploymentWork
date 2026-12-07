#pragma once

#include "Component/Component.h"
#include "Core/GameObject.h"
#include <SimpleMath.h>
#include <vector>

struct TransformComponent : public Component
{
	// 親空間での位置。親がいなければワールド位置。
	DirectX::SimpleMath::Vector3 localPosition = DirectX::SimpleMath::Vector3::Zero;
	// 親空間での回転。親がいなければワールド回転。
	DirectX::SimpleMath::Quaternion localRotation = DirectX::SimpleMath::Quaternion::Identity;
	// 親に対する各軸の拡縮倍率。
	DirectX::SimpleMath::Vector3 localScale = DirectX::SimpleMath::Vector3::One;

	// 階層を反映した描画・座標変換用の行列。
	DirectX::SimpleMath::Matrix worldMatrix = DirectX::SimpleMath::Matrix::Identity;
	// 階層反映後のワールド位置。
	DirectX::SimpleMath::Vector3 worldPosition = DirectX::SimpleMath::Vector3::Zero;
	// 階層反映後のワールド回転。
	DirectX::SimpleMath::Quaternion worldRotation = DirectX::SimpleMath::Quaternion::Identity;
	// 階層反映後の各軸の拡縮倍率。
	DirectX::SimpleMath::Vector3 worldScale = DirectX::SimpleMath::Vector3::One;

	// ローカル変換の基準となる親ID。ルートなら無効ID。
	GameObjectId parentId = INVALID_GAME_OBJECT_ID;
	// このオブジェクトを直接の親とする子のID一覧。
	std::vector<GameObjectId> childIds;

	// trueならTransformSystemでワールド変換を再計算する。
	bool dirty = true;
};
