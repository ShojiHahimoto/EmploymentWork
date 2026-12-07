#pragma once

#include "Component/StateComponent.h"
#include "Core/GameObject.h"

class World;
struct TransformComponent;

class PlayerFacingSystem
{
public:
	/// <summary>対戦プレイヤーの論理上の向きを更新する。</summary>
	/// <param name="world">対戦参加者とその状態を保持するWorld。</param>
	static void Update(World& world);

private:
	/// <summary>対象プレイヤーが振り向ける場合に、相手側を向かせる。</summary>
	/// <param name="world">両者の状態と座標を保持するWorld。</param>
	/// <param name="objectId">更新対象のプレイヤーID。</param>
	static void UpdatePlayerFacing(World& world, GameObjectId objectId);
	/// <summary>現在の接地状態と行動で振り向けるか判定する。</summary>
	/// <param name="state">判定対象のプレイヤー状態。</param>
	/// <returns>相手との位置関係で向きを更新できる場合はtrue。</returns>
	static bool ShouldUpdateFacing(const StateComponent& state);
	/// <summary>相手との左右関係を論理上の向きに反映する。</summary>
	/// <param name="world">相手とその座標を参照するWorld。</param>
	/// <param name="objectId">更新対象のプレイヤーID。</param>
	/// <param name="state">向きの書き込み先。</param>
	/// <param name="transform">更新対象の現在座標。</param>
	static void ApplyFacingFromOpponent(
		World& world,
		GameObjectId objectId,
		StateComponent& state,
		const TransformComponent& transform);
};
