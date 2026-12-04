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

	float forwardWalkSpeed = 0.0f;
	float backwardWalkSpeed = 0.0f;
	float jumpInitialVelocity = 0.0f;
	float frontJumpHorizontalVelocity = 0.0f;
	float backJumpHorizontalVelocity = 0.0f;
	float riseGravityPerFrame = 0.0f;
	float fallGravityPerFrame = 0.0f;
	int maxHp = 0;
	DirectX::SimpleMath::Vector3 modelScale = DirectX::SimpleMath::Vector3::One;
	CharacterBoxParameterData pushBox;
	CharacterBoxParameterData hurtBox;
};

/// <summary>キャラクターに割り当てる前後の投げ。</summary>
struct CharacterThrowSlots
{
	/// <summary>前投げに割り当てた成立スロットID。</summary>
	std::string front;
	/// <summary>後ろ投げに割り当てた成立スロットID。</summary>
	std::string back;
};

/// <summary>キャラクターの基本設定と技の割り当て。</summary>
struct CharacterData
{
	CharacterParameterData parameter;
	std::vector<CharacterAssignedAttackData> attacks;
	/// <summary>前後の投げの割り当て。</summary>
	CharacterThrowSlots throws;
};
