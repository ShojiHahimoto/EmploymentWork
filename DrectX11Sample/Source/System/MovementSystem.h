#pragma once

#include "Data/AttackData.h"

#include <SimpleMath.h>

#include <string>

struct StateComponent;
struct TransformComponent;
struct VelocityComponent;
struct CharacterAttackDataComponent;
struct HitBoxComponent;
class World;

class MovementSystem
{
public:
	/// <summary>このフレームの対戦オブジェクトの移動を反映する。</summary>
	/// <param name="world">移動に必要な状態、座標、速度を保持するWorld。</param>
	static void Update(World& world);

	/// <summary>全軸のフレームあたりの移動量を置き換える。</summary>
	/// <param name="velocity">移動量の反映先。</param>
	/// <param name="value">設定するXYZ移動量。</param>
	static void SetVelocity(VelocityComponent& velocity, const DirectX::SimpleMath::Vector3& value);
	/// <summary>
	/// VelocityComponent の X 成分だけを上書きする。
	/// </summary>
	/// <param name="velocity">変更する VelocityComponent。</param>
	/// <param name="value">設定する X 方向の移動量。</param>
	static void SetVelocityX(VelocityComponent& velocity, float value);
	/// <summary>
	/// VelocityComponent の Y 成分だけを上書きする。
	/// </summary>
	/// <param name="velocity">変更する VelocityComponent。</param>
	/// <param name="value">設定する Y 方向の移動量。</param>
	static void SetVelocityY(VelocityComponent& velocity, float value);
	/// <summary>
	/// VelocityComponent の Z 成分だけを上書きする。
	/// </summary>
	/// <param name="velocity">変更する VelocityComponent。</param>
	/// <param name="value">設定する Z 方向の移動量。</param>
	static void SetVelocityZ(VelocityComponent& velocity, float value);
	/// <summary>現在の移動量に各軸の差分を加える。</summary>
	/// <param name="velocity">加算先の移動量。</param>
	/// <param name="value">加えるXYZ移動量。</param>
	static void AddVelocity(VelocityComponent& velocity, const DirectX::SimpleMath::Vector3& value);
	/// <summary>
	/// VelocityComponent の Y 成分に移動量を加算する。
	/// </summary>
	/// <param name="velocity">変更する VelocityComponent。</param>
	/// <param name="value">加算する Y 方向の移動量。</param>
	static void AddVelocityY(VelocityComponent& velocity, float value);

	/// <summary>指定した技フレームの実移動オフセットを線形補間で取得する。</summary>
	/// <param name="movementKeys">フレーム順の打撃または投げの実移動キー。</param>
	/// <param name="actionFrame">評価する0始まりの技フレーム。</param>
	/// <returns>技開始位置からの前後・上下オフセット。未開始またはキーがなければゼロ。</returns>
static DirectX::SimpleMath::Vector2 SampleAttackMovementOffset(
		const std::vector<AttackMovementKeyData>& movementKeys, int actionFrame);

private:
	/// <summary>
	/// 空中またはジャンプ・落下中の Player に重力を加算する。
	/// </summary>
	/// <param name="world">重力対象の Component を取得する World。</param>
	static void ApplyAirGravity(World& world);
	/// <summary>
	/// 攻撃中の movementKeys から今フレームの実移動差分を計算し、Transform へ反映する。
	/// </summary>
	/// <param name="world">攻撃中 Player の Component を取得する World。</param>
	static void ApplyAttackMovement(World& world);
	/// <summary>
	/// VelocityComponent の移動量を TransformComponent のローカル座標へ反映する。
	/// </summary>
	/// <param name="world">移動対象の Component を取得する World。</param>
	static void ApplyVelocityToTransform(World& world);
	/// <summary>攻撃固有の重力停止を除いた通常の重力適用条件を判定する。</summary>
	/// <param name="transform">既存の位置判定用引数。</param>
	/// <param name="state">接地状態。</param>
	/// <returns>非接地ならtrue。</returns>
	static bool ShouldApplyGravity(const TransformComponent& transform, const StateComponent& state);
	/// <summary>実行中の技データを基準に、地上技と必殺技の重力を停止する。</summary>
	/// <param name="state">攻撃状態を確認する状態。</param>
	/// <param name="hitBox">実行中の技スロット。未取得なら通常の重力判定に任せる。</param>
	/// <param name="attackData">キャラクターへ割り当てた技データ。</param>
	/// <returns>地上技または必殺技を実行中ならtrue。</returns>
	static bool IsAttackGravitySuppressed(const StateComponent& state,
		const HitBoxComponent* hitBox, const CharacterAttackDataComponent* attackData);

	/// <summary>
	/// CharacterAttackDataComponent から現在攻撃スロットに対応する技データを探す。
	/// </summary>
	/// <param name="attackData">検索対象のキャラクター技データ。</param>
	/// <param name="attackSlotId">現在実行中の攻撃スロット ID。</param>
	/// <returns>見つかった割り当て技。存在しない場合は nullptr。</returns>
	static const CharacterAssignedAttackData* FindAssignedAttack(
		const CharacterAttackDataComponent* attackData,
		const std::string& attackSlotId);
};
