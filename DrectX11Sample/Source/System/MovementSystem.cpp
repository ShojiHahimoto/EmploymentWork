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
	// 重力で速度を更新し、技の位置を設定してから、現在の速度を座標に加える。
	ApplyAirGravity(world);
	ApplyAttackMovement(world);
	ApplyVelocityToTransform(world);
}

void MovementSystem::SetVelocity(VelocityComponent& velocity, const Vector3& value)
{
	velocity.velocity = value;
}

void MovementSystem::SetVelocityX(VelocityComponent& velocity, float value)
{
	velocity.velocity.x = value;
}

void MovementSystem::SetVelocityY(VelocityComponent& velocity, float value)
{
	velocity.velocity.y = value;
}

void MovementSystem::SetVelocityZ(VelocityComponent& velocity, float value)
{
	velocity.velocity.z = value;
}

void MovementSystem::AddVelocity(VelocityComponent& velocity, const Vector3& value)
{
	velocity.velocity += value;
}

void MovementSystem::AddVelocityY(VelocityComponent& velocity, float value)
{
	velocity.velocity.y += value;
}

void MovementSystem::ApplyAirGravity(World& world)
{
	// 座標・性能・状態・速度が揃うオブジェクトを対象にする。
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

		// 成立中の投げは投げシステムが座標を設定するため、重力を適用しない。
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

		// 上昇中と下降中で重力を切り替え、次に反映する縦速度を更新する。
		state->isGrounded = false;
		const float gravity = velocity->velocity.y > 0.0f
			? characterParameter->parameter.riseGravityPerFrame
			: characterParameter->parameter.fallGravityPerFrame;
		AddVelocityY(*velocity, gravity);
	}
}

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

		// 打撃・投げの始動以外では技の移動基準を解除する。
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

Vector2 MovementSystem::SampleAttackMovementOffset(
	const std::vector<AttackMovementKeyData>& movementKeys, int actionFrame)
{
	if (movementKeys.empty() || actionFrame < 0)
	{
		return Vector2::Zero;
	}

	// 前後のキーを探し、先頭より前は開始位置から最初のキーへ寄せる。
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
	// 最後のキーを過ぎたらオフセットを保持し、キー間だけ線形補間する。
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
