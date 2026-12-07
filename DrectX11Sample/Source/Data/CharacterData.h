#pragma once

#include "Data/AttackData.h"

#include <SimpleMath.h>

#include <string>
#include <vector>

/// <summary>
/// キャラクターごとの PushBox / HurtBox 初期形状を保持する。
/// </summary>
struct CharacterBoxParameterData
{
	// キャラクター座標を基準にした中心オフセット。
	DirectX::SimpleMath::Vector2 offset = DirectX::SimpleMath::Vector2::Zero;

	// 2D AABB の横幅と高さ。
	DirectX::SimpleMath::Vector2 size = DirectX::SimpleMath::Vector2::Zero;
};

/// <summary>
/// キャラクターごとに変わる移動、ジャンプ、重力、見た目、当たり判定初期値などの基本パラメータ。
/// </summary>
struct CharacterParameterData
{
	// CharacterData フォルダ名と対応するキャラクター ID。
	std::string characterId;
	// UI やデバッグ表示で使うキャラクター名。
	std::string characterName;

	// 前歩きの1フレームあたりの移動量。
	float forwardWalkSpeed = 0.0f;
	// 後ろ歩きの1フレームあたりの移動量。
	float backwardWalkSpeed = 0.0f;
	// 離陸フレームに設定する上方向の初速。
	float jumpInitialVelocity = 0.0f;
	// 前ジャンプの離陸時に使う横移動量。
	float frontJumpHorizontalVelocity = 0.0f;
	// 後ろジャンプの離陸時に使う横移動量。
	float backJumpHorizontalVelocity = 0.0f;
	// 上昇中に1フレームごとに縦速度へ加える重力。
	float riseGravityPerFrame = 0.0f;
	// 下降中に1フレームごとに縦速度へ加える重力。
	float fallGravityPerFrame = 0.0f;
	// 生成時の最大HP。
	int maxHp = 0;
	// モデル表示用の各軸の拡縮倍率。
	DirectX::SimpleMath::Vector3 modelScale = DirectX::SimpleMath::Vector3::One;
	// 生成時に使う押し合い判定の形状。
	CharacterBoxParameterData pushBox;
	// 生成時に使う被弾判定の形状。
	CharacterBoxParameterData hurtBox;
};

/// <summary>キャラクターに割り当てる前後の投げ。</summary>
struct CharacterThrowSlots
{
	// 前投げに割り当てた成立スロットID。
	std::string front;
	// 後ろ投げに割り当てた成立スロットID。
	std::string back;
};

/// <summary>キャラクターの基本設定と技の割り当て。</summary>
struct CharacterData
{
	// 生成時に個体へ適用する基本性能。
	CharacterParameterData parameter;
	// 読み込み済みの打撃の割り当て一覧。
	std::vector<CharacterAssignedAttackData> attacks;
	// 前後の投げの割り当て。
	CharacterThrowSlots throws;
};
