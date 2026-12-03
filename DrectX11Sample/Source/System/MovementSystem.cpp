#include "System/MovementSystem.h"

#include "Component/CharacterParameterComponent.h"
#include "Data/KeyframeSearch.h"
#include "Component/CharacterAttackDataComponent.h"
#include "Component/HitBoxComponent.h"
#include "Component/StateComponent.h"
#include "Component/TransformComponent.h"
#include "Component/VelocityComponent.h"
#include "System/TransformSystem.h"
#include "Core/World.h"
#include "Data/ThrowData.h"

#include <algorithm>

using namespace DirectX::SimpleMath;

void MovementSystem::Update(World& world)
{
	ApplyAirGravity(world);
	ApplyAttackMovement(world);
	ApplyVelocityToTransform(world);
}

/// <summary>
/// VelocityComponent の移動量をまとめて上書きする。
/// </summary>
/// <param name="velocity">変更する VelocityComponent。</param>
/// <param name="value">設定する 1 フレーム分の移動量。</param>
void MovementSystem::SetVelocity(VelocityComponent& velocity, const Vector3& value)
{
	velocity.velocity = value;
}

/// <summary>
/// VelocityComponent の X 成分だけを上書きする。
/// </summary>
/// <param name="velocity">変更する VelocityComponent。</param>
/// <param name="value">設定する X 方向の移動量。</param>
void MovementSystem::SetVelocityX(VelocityComponent& velocity, float value)
{
	velocity.velocity.x = value;
}

/// <summary>
/// VelocityComponent の Y 成分だけを上書きする。
/// </summary>
/// <param name="velocity">変更する VelocityComponent。</param>
/// <param name="value">設定する Y 方向の移動量。</param>
void MovementSystem::SetVelocityY(VelocityComponent& velocity, float value)
{
	velocity.velocity.y = value;
}

/// <summary>
/// VelocityComponent の Z 成分だけを上書きする。
/// </summary>
/// <param name="velocity">変更する VelocityComponent。</param>
/// <param name="value">設定する Z 方向の移動量。</param>
void MovementSystem::SetVelocityZ(VelocityComponent& velocity, float value)
{
	velocity.velocity.z = value;
}

/// <summary>
/// VelocityComponent に外力や技移動などの追加移動量を加算する。
/// </summary>
/// <param name="velocity">変更する VelocityComponent。</param>
/// <param name="value">加算する 1 フレーム分の移動量。</param>
void MovementSystem::AddVelocity(VelocityComponent& velocity, const Vector3& value)
{
	velocity.velocity += value;
}

/// <summary>
/// VelocityComponent の Y 成分に移動量を加算する。
/// </summary>
/// <param name="velocity">変更する VelocityComponent。</param>
/// <param name="value">加算する Y 方向の移動量。</param>
void MovementSystem::AddVelocityY(VelocityComponent& velocity, float value)
{
	velocity.velocity.y += value;
}

/// <summary>
/// 空中またはジャンプ・落下中の Player に重力を加算する。
/// </summary>
/// <param name="world">重力対象の Component を取得する World。</param>
void MovementSystem::ApplyAirGravity(World& world)
{
	for (GameObject& object : world.GetGameObjects())
	{
		TransformComponent* transform = world.GetTransform(object.id);
		CharacterParameterComponent* characterParameter = world.GetComponent<CharacterParameterComponent>(object.id);
		StateComponent* state = world.GetComponent<StateComponent>(object.id);
		VelocityComponent* velocity = world.GetComponent<VelocityComponent>(object.id);
		if (!transform || !characterParameter || !state || !velocity)
		{
			continue;
		}

		if (state->currentActionState == PlayerActionState::ThrowLocked)
		{
			continue;
		}

		const HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(object.id);
		const CharacterAttackDataComponent* attackData = world.GetComponent<CharacterAttackDataComponent>(object.id);

		if (IsAttackGravitySuppressed(*state, hitBox, attackData))
		{
			// 開始時の慣性だけを消す。技の移動キーは後続処理で反映する。
			if (state->actionFrame == 0)
			{
				SetVelocityY(*velocity, 0.0f);
			}

			continue;
		}

		if (!ShouldApplyGravity(*transform, *state))
		{
			continue;
		}

		state->isGrounded = false;
		const float gravity = velocity->velocity.y > 0.0f
			? characterParameter->parameter.riseGravityPerFrame
			: characterParameter->parameter.fallGravityPerFrame;
		AddVelocityY(*velocity, gravity);
	}
}

/// <summary>
/// VelocityComponent の移動量を TransformComponent のローカル座標へ反映する。
/// </summary>
/// <param name="world">移動対象の Component を取得する World。</param>
void MovementSystem::ApplyVelocityToTransform(World& world)
{
	for (GameObject& object : world.GetGameObjects())
	{
		TransformComponent* transform = world.GetTransform(object.id);
		VelocityComponent* velocity = world.GetComponent<VelocityComponent>(object.id);
		if (!transform || !velocity)
		{
			continue;
		}

		// Velocity は 1 フレームあたりの移動量として扱い、localPosition へ即時反映する。
		TransformSystem::SetLocalPosition(
			*transform,
			TransformSystem::GetLocalPosition(*transform) + velocity->velocity);
	}
}

/// <summary>
/// 攻撃中の movementKeys から今フレームの実移動差分を計算し、Transform へ反映する。
/// </summary>
/// <param name="world">攻撃中 Player の Component を取得する World。</param>
void MovementSystem::ApplyAttackMovement(World& world)
{
	for (GameObject& object : world.GetGameObjects())
	{
		TransformComponent* transform = world.GetTransform(object.id);
		StateComponent* state = world.GetComponent<StateComponent>(object.id);
		HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(object.id);
		CharacterAttackDataComponent* attackData = world.GetComponent<CharacterAttackDataComponent>(object.id);
		if (!transform || !state || !hitBox || !attackData)
		{
			continue;
		}

		state->attackMovementAboveGround = false;
		if (state->currentActionState != PlayerActionState::GroundAttack
			&& state->currentActionState != PlayerActionState::AirAttack
			&& state->currentActionState != PlayerActionState::ThrowStartup)
		{
			state->hasAttackMovementBase = false;
			continue;
		}

		// 実行中の打撃または投げの移動キーを取得する。
		const CharacterAssignedAttackData* assignedAttack = FindAssignedAttack(attackData, hitBox->currentAttack.slotId);
		const auto* throwData = world.GetCommonThrow();
		const auto* movementKeys = state->currentActionState == PlayerActionState::ThrowStartup
			? (throwData ? &throwData->movementKeys : nullptr)
			: (assignedAttack ? &assignedAttack->attack.movementKeys : nullptr);

		// 地上技の開始時に、終了後の復帰先Yを記録する。
		if (state->actionFrame == 0 && state->isGrounded
			&& state->currentActionState != PlayerActionState::AirAttack)
		{
			if (state->hasGroundAttackOrigin)
			{
				auto position = TransformSystem::GetLocalPosition(*transform);
				position.y = state->groundAttackOriginY;
				TransformSystem::SetLocalPosition(*transform, position);
			}

			state->hasGroundAttackOrigin = movementKeys && !movementKeys->empty();
			if (state->hasGroundAttackOrigin)
			{
				state->groundAttackOriginY = TransformSystem::GetLocalPosition(*transform).y;
			}
		}

		if (!movementKeys || movementKeys->empty())
		{
			state->hasAttackMovementBase = false;
			continue;
		}

		// 現在と前フレームのキーから移動差分を求める。
		const Vector2 currentOffset = SampleAttackMovementOffset(*movementKeys, state->actionFrame);
		const Vector2 previousOffset = state->actionFrame > 0
			? SampleAttackMovementOffset(*movementKeys, state->actionFrame - 1)
			: Vector2::Zero;
		const Vector2 delta = currentOffset - previousOffset;

		// 技開始時のYを縦移動の基準にする。
		if (!state->hasAttackMovementBase || state->actionFrame == 0)
		{
			state->attackMovementBaseY = TransformSystem::GetLocalPosition(*transform).y;
			state->hasAttackMovementBase = true;
		}

		const float facingSign = state->actionStartFacingDirection == FacingDirection::Right ? 1.0f : -1.0f;
		Vector3 position = TransformSystem::GetLocalPosition(*transform);
		// 横は向き付きの差分、縦は基準からのキー値を反映する。
		position.x += delta.x * facingSign;
		position.y = state->attackMovementBaseY + currentOffset.y;
		// 着地処理で使うキー値と離陸判定を保存する。
		state->attackMovementOffsetY = currentOffset.y;
		state->attackMovementAboveGround = state->hasGroundAttackOrigin
			&& position.y > state->groundAttackOriginY + 0.0001f;
		if (const auto* velocity = world.GetComponent<VelocityComponent>(object.id))
		{
			// 縦速度を次フレームの移動基準に積む。
			state->attackMovementBaseY += velocity->velocity.y;
		}
		TransformSystem::SetLocalPosition(*transform, position);
	}
}

/// <summary>実行中の技データを基準に、地上技と必殺技の重力を停止する。</summary>
/// <param name="state">攻撃状態を確認する状態。</param>
/// <param name="hitBox">実行中の技スロット。未取得なら通常の重力判定に任せる。</param>
/// <param name="attackData">キャラクターへ割り当てた技データ。</param>
/// <returns>地上技または必殺技を実行中ならtrue。</returns>
bool MovementSystem::IsAttackGravitySuppressed(const StateComponent& state,
	const HitBoxComponent* hitBox, const CharacterAttackDataComponent* attackData)
{
	if ((state.currentActionState != PlayerActionState::GroundAttack
		&& state.currentActionState != PlayerActionState::AirAttack) || !hitBox)
	{
		return false;
	}

	const CharacterAssignedAttackData* assignedAttack = FindAssignedAttack(attackData, hitBox->currentAttack.slotId);
	if (!assignedAttack)
	{
		return false;
	}

	return assignedAttack->attack.usableState == AttackUsableState::Ground
		|| assignedAttack->attack.attackKind == AttackKind::Special;
}

/// <summary>攻撃固有の重力停止を除いた通常の重力適用条件を判定する。</summary>
/// <param name="transform">既存の位置判定用引数。</param>
/// <param name="state">接地状態。</param>
/// <returns>非接地ならtrue。</returns>
bool MovementSystem::ShouldApplyGravity(const TransformComponent& transform, const StateComponent& state)
{
	//if (state.currentActionState == PlayerActionState::VerticalJump
	//	|| state.currentActionState == PlayerActionState::FrontJump
	//	|| state.currentActionState == PlayerActionState::BackJump
	//	|| state.currentActionState == PlayerActionState::Fall
	//	|| state.currentActionState == PlayerActionState::AirAttack)
	if(!state.isGrounded)
	{
		return true;
	}

	return false;

	//if (!state.isGrounded)
	//{
	//	return true;
	//}

	//return TransformSystem::GetLocalPosition(transform).y > 0.0f;
}

/// <summary>
/// 攻撃開始位置から見た相対移動量を、movementKeys から線形補間して取得する。
/// </summary>
/// <param name="movementKeys">打撃または投げの移動キー。</param>
/// <param name="actionFrame">攻撃開始を 0 とする現在フレーム。</param>
/// <returns>攻撃開始地点からの相対移動量。キーがない場合は 0。</returns>
Vector2 MovementSystem::SampleAttackMovementOffset(
	const std::vector<AttackMovementKeyData>& movementKeys, int actionFrame)
{
	if (movementKeys.empty() || actionFrame < 0)
	{
		return Vector2::Zero;
	}

	auto [previousKey, nextKey] = KeyframeSearch::FindNeighbors(movementKeys, actionFrame);

	if (!previousKey && nextKey)
	{
		if (nextKey->frame <= 0)
		{
			return nextKey->offset;
		}

		const float rate = std::clamp(
			static_cast<float>(actionFrame) / static_cast<float>(nextKey->frame),
			0.0f,
			1.0f);
		return Vector2::Lerp(Vector2::Zero, nextKey->offset, rate);
	}
	if (previousKey && !nextKey)
	{
		return previousKey->offset;
	}
	if (previousKey && nextKey && previousKey->frame != nextKey->frame)
	{
		const float rate = std::clamp(
			static_cast<float>(actionFrame - previousKey->frame) / static_cast<float>(nextKey->frame - previousKey->frame),
			0.0f,
			1.0f);
		return Vector2::Lerp(previousKey->offset, nextKey->offset, rate);
	}
	if (previousKey)
	{
		return previousKey->offset;
	}

	return Vector2::Zero;
}

/// <summary>
/// CharacterAttackDataComponent から現在攻撃スロットに対応する技データを探す。
/// </summary>
/// <param name="attackData">検索対象のキャラクター技データ。</param>
/// <param name="attackSlotId">現在実行中の攻撃スロット ID。</param>
/// <returns>見つかった割り当て技。存在しない場合は nullptr。</returns>
const CharacterAssignedAttackData* MovementSystem::FindAssignedAttack(
	const CharacterAttackDataComponent* attackData,
	const std::string& attackSlotId)
{
	if (!attackData || attackSlotId.empty())
	{
		return nullptr;
	}

	for (const CharacterAssignedAttackData& assignedAttack : attackData->attacks)
	{
		if (assignedAttack.slotId == attackSlotId)
		{
			return &assignedAttack;
		}
	}

	return nullptr;
}
