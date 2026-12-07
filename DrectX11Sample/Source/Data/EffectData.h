#pragma once

#include <SimpleMath.h>

#include <string>
#include <vector>

enum class EffectBlendMode
{
	// 粒子のアルファ値で背景と通常合成する。
	Alpha,
	// 粒子の色を背景へ加算する。
	Additive,
	// 未知の指定。読み込み時は加算合成に置き換える。
	Unknown
};

/// <summary>
/// エフェクト内の 1 種類の粒子発生設定を保持する。
/// </summary>
struct EffectEmitterData
{
	// このエミッターが粒子を発生させる EffectComponent::currentFrame。
	int startFrame = 0;
	// startFrame に同時生成する粒子数。
	int emitCount = 1;
	// 生成した粒子が生きるフレーム数。
	int particleLifeFrames = 12;
	// 空文字なら EffectRenderSystem の白テクスチャを使う。
	std::string texturePath;
	// Alpha は通常合成、Additive は火花や光用の加算合成。
	EffectBlendMode blendMode = EffectBlendMode::Additive;
	// false の場合はモデルより手前に重ねる演出として描画する。
	bool depthEnabled = false;
	// エフェクト発生位置からの基準オフセット。
	DirectX::SimpleMath::Vector3 baseOffset = DirectX::SimpleMath::Vector3::Zero;
	// 粒子ごとのランダムな発生範囲。
	DirectX::SimpleMath::Vector2 spawnRange = DirectX::SimpleMath::Vector2::Zero;
	// X/Y方向の初速の下限。単位は1フレームあたりの移動量。
	DirectX::SimpleMath::Vector2 velocityMin = DirectX::SimpleMath::Vector2::Zero;
	// X/Y方向の初速の上限。同じ範囲から粒子ごとに抽選する。
	DirectX::SimpleMath::Vector2 velocityMax = DirectX::SimpleMath::Vector2::Zero;
	// 毎フレーム速度へ加算する値。
	DirectX::SimpleMath::Vector2 acceleration = DirectX::SimpleMath::Vector2::Zero;
	// 粒子が発生したときの大きさ。
	float startScale = 0.4f;
	// 粒子の寿命末尾に向けて補間する大きさ。
	float endScale = 0.0f;
	// 粒子が発生したときのRGBA。
	DirectX::SimpleMath::Color startColor = DirectX::SimpleMath::Color(1.0f, 0.8f, 0.2f, 0.9f);
	// 粒子の寿命末尾に向けて補間するRGBA。
	DirectX::SimpleMath::Color endColor = DirectX::SimpleMath::Color(1.0f, 0.2f, 0.05f, 0.0f);
	// 粒子の回転速度の下限。単位は度/フレーム。
	float angularVelocityMin = -10.0f;
	// 粒子の回転速度の上限。単位は度/フレーム。
	float angularVelocityMax = 10.0f;
};

/// <summary>
/// assets/EffectData 配下の JSON 1 つに対応するエフェクト定義。
/// </summary>
struct EffectData
{
	// シーン内のエフェクト定義を参照するID。
	std::string effectDataId;
	// 定義の表示名。省略時はIDを使う。
	std::string displayName;
	// エフェクト全体の再生期間を表すフレーム数。
	int totalFrames = 20;
	// 再生期間の終端で先頭から再生する場合はtrue。
	bool loop = false;
	// 発生時刻や粒子の挙動を個別に指定するエミッター群。
	std::vector<EffectEmitterData> emitters;
};
