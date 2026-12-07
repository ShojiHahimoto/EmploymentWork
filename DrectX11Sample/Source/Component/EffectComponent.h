#pragma once

#include "Component/Component.h"
#include "Core/GameObject.h"
#include "Data/EffectData.h"

#include <SimpleMath.h>

#include <string>
#include <vector>

/// <summary>
/// 実行中の 1 粒子分の状態を保持する。
/// </summary>
struct EffectParticleRuntime
{
	// 粒子の現在のワールド座標。
	DirectX::SimpleMath::Vector3 position = DirectX::SimpleMath::Vector3::Zero;
	// 更新1回あたりのXY移動量。
	DirectX::SimpleMath::Vector2 velocity = DirectX::SimpleMath::Vector2::Zero;
	// 更新1回あたりにXYの速度へ加える量。
	DirectX::SimpleMath::Vector2 acceleration = DirectX::SimpleMath::Vector2::Zero;
	// 生成時の描画倍率。
	float startScale = 1.0f;
	// 寿命の末尾で使う描画倍率。
	float endScale = 1.0f;
	// 粒子の現在の描画角度。単位は度。
	float rotationDegrees = 0.0f;
	// 更新1回で描画角度に加える度数。
	float angularVelocityDegrees = 0.0f;
	// 粒子の生成から経過したフレーム数。
	int ageFrames = 0;
	// 粒子が生存するフレーム数。
	int lifeFrames = 1;
	// 生成時の描画色と不透明度。
	DirectX::SimpleMath::Color startColor = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f);
	// 寿命の末尾で使う描画色と不透明度。
	DirectX::SimpleMath::Color endColor = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 0.0f);
	// 粒子に貼るテクスチャのパス。
	std::string texturePath;
	// 描画先の色と粒子の色を合成する方式。
	EffectBlendMode blendMode = EffectBlendMode::Additive;
	// trueの場合はシーンの深度を使って遮蔽を判定する。
	bool depthEnabled = false;
	// 更新と描画の対象になる生存中の粒子ならtrue。
	bool alive = true;
};

/// <summary>
/// World 上で再生中のエフェクト状態を保持する Component。
/// </summary>
struct EffectComponent : public Component
{
	// 生成時にコピーする再生元エフェクトの定義。
	EffectData effectData;
	// 左右反転が必要な値に掛ける符号。右向きは+1、左向きは-1。
	float facingSign = 1.0f;
	// 固定エフェクトの粒子発生基準となる、生成要求時のワールド座標。
	DirectX::SimpleMath::Vector3 spawnWorldPosition = DirectX::SimpleMath::Vector3::Zero;
	// 追従エフェクトの対象用に予約しているオブジェクトID。
	GameObjectId followTargetId = INVALID_GAME_OBJECT_ID;
	// trueなら現在のエフェクト座標、falseなら生成時の座標を発生基準に使う。
	bool followTarget = false;
	// 現在処理している0始まりのエフェクト再生フレーム。
	int currentFrame = 0;
	// エフェクトの再生処理が有効ならtrue。
	bool playing = true;
	// 各エミッターが現在の再生周期で粒子を生成済みかを示すフラグ。
	std::vector<bool> emittedEmitters;
	// このエフェクトが生成し、更新・描画する粒子の実行時状態。
	std::vector<EffectParticleRuntime> particles;
};
