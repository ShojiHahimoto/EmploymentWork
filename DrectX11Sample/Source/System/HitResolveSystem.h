#pragma once

#include "Core/GameObject.h"

class World;
struct HitCollisionResult;

enum class GuardType
{
	None,
	Stand,
	Crouch
};

class HitResolveSystem
{
public:
	/// <summary>HitCollisionSystem が収集したヒット結果を、State や HitBox の結果へ確定する。</summary>
	/// <param name="world">ヒット結果と Component を保持する World。</param>
	static void Update(World& world);
	// 終了後の表示をフェードさせるフレーム数。
	static constexpr int ComboFadeFrames = 10;

	/// <summary>被弾硬直が解けたコンボを終了し、終了済みの表示時間を進める。</summary>
	/// <param name="world">対戦中の選手を保持するWorld。</param>
	/// <param name="endCombos">ラウンド終了によりすべてのコンボを閉じる場合はtrue。</param>
	static void UpdateCombos(World& world, bool endCombos = false);
	/// <summary>
	/// 防御側 HP を攻撃力分だけ減算し、0 未満にならないように丸める。
	/// </summary>
	/// <param name="world">防御側 HealthComponent を取得する World。</param>
	/// <param name="defenderId">防御側 GameObject ID。</param>
	/// <param name="damage">減算する攻撃力。</param>
	static void ApplyDamage(World& world, GameObjectId defenderId, int damage);
	/// <summary>黄色ゲージに直前のHPを残す状態か判定する。</summary>
	/// <param name="world">対戦中の選手と投げの状態。</param>
	/// <param name="playerId">対象の選手。</param>
	/// <returns>黄色を保持するならtrue。</returns>
	static bool ShouldHoldDamage(const World& world, GameObjectId playerId);
	/// <summary>黄色表示が終わった選手のHPを全回復する。</summary>
	/// <param name="world">トレーニング中の対戦World。</param>
	static void RestoreTrainingHealth(World& world);

private:
	/// <summary>
	/// 攻撃側の currentAttack に、今回の攻撃が既にヒット済みであることを記録する。
	/// </summary>
	/// <param name="world">攻撃側 HitBoxComponent を取得する World。</param>
	/// <param name="attackerId">攻撃側 GameObject ID。</param>
	static void MarkAttackAsHit(World& world, GameObjectId attackerId);
	/// <summary>
	/// 防御側を被弾状態へ遷移させ、実行中の攻撃情報を消す。
	/// </summary>
	/// <param name="world">防御側 Component を取得する World。</param>
	/// <param name="defenderId">防御側 GameObject ID。</param>
	/// <param name="hitstunFrames">Hitstun を維持するフレーム数。</param>
	static void ApplyHitstun(World& world, GameObjectId defenderId, int hitstunFrames);
	/// <summary>
	/// 防御側をガード硬直状態へ遷移させ、実行中の攻撃情報を消す。
	/// </summary>
	/// <param name="world">防御側 Component を取得する World。</param>
	/// <param name="defenderId">防御側 GameObject ID。</param>
	/// <param name="guardstunFrames">ガード硬直を維持するフレーム数。</param>
	/// <param name="guardType">立ち/しゃがみのどちらのガード硬直に入れるか。</param>
	static void ApplyGuardstun(World& world, GameObjectId defenderId, int guardstunFrames, GuardType guardType);
	/// <summary>
	/// 確定済みのヒットまたはガードから、位置補正や吹き飛び用の被弾反応リクエストを作る。
	/// </summary>
	/// <param name="world">リクエストを蓄積する World。</param>
	/// <param name="result">HitCollisionSystem が収集した攻撃接触結果。</param>
	/// <param name="guarded">ガードとして解決された場合は true。</param>
	/// <param name="defenderWasGrounded">HitResolve 前の防御側が接地していた場合は true。</param>
	static void QueueHitReaction(World& world, const HitCollisionResult& result, bool guarded, bool defenderWasGrounded);
};
