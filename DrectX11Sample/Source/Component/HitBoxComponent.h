#pragma once

#include "Component/Component.h"

#include <SimpleMath.h>

#include <string>

/// <summary>
/// 2D AABB 判定に使う矩形情報。
/// </summary>
struct HitBoxRect2D
{
	// オブジェクト原点から矩形中心までの距離。向きに応じてXを反転する。
	DirectX::SimpleMath::Vector2 offset = DirectX::SimpleMath::Vector2::Zero;
	// 矩形の全幅と全高。両軸が正のとき判定とデバッグ描画に使う。
	DirectX::SimpleMath::Vector2 size = DirectX::SimpleMath::Vector2::One;
	// この矩形を有効な判定候補に含める場合はtrue。
	bool enabled = true;
};

/// <summary>
/// 現在実行中の攻撃スロットと、この攻撃中に相手へヒット済みかを保持する。
/// </summary>
struct CurrentAttackData
{
	// 実行中の技の割り当て先ID。空文字は実行中の技なし。
	std::string slotId;
	// この攻撃中に相手への接触が確定済みならtrue。再判定の抑止に使う。
	bool hasHit = false;
};

/// <summary>
/// プレイヤーの押し合い、被弾、現在攻撃情報をまとめて保持する Component。
/// </summary>
struct HitBoxComponent : public Component
{
	// プレイヤー間や壁との押し合いに使う矩形。
	HitBoxRect2D pushBox;
	// 相手の攻撃との接触を調べる被弾判定。
	HitBoxRect2D hurtBox;
	// 実行中の技スロットと接触済みフラグ。
	CurrentAttackData currentAttack;
};
