#include "System/PlayerControlSystem.h"

#include "Component/CharacterParameterComponent.h"
#include "Core/Debugger.h"
#include "Component/TransformComponent.h"
#include "System/MovementSystem.h"
#include "System/TransformSystem.h"
#include "Core/World.h"

using namespace DirectX::SimpleMath;

void PlayerControlSystem::Update(World& world)
{
	// プレイヤーだけを対象に、すでに確定している行動を適用する。
	for (GameObject& object : world.GetGameObjects())
	{
		if (object.tag != GameObjectTag::Player)
		{
			continue;
		}

		UpdatePlayer(world, object.id);
	}
}

void PlayerControlSystem::UpdatePlayer(World& world, GameObjectId objectId)
{
	// 確定行動と基本性能、移動量と姿勢の反映先を取得する。
	VelocityComponent* velocity = world.GetComponent<VelocityComponent>(objectId);
	StateComponent* state = world.GetComponent<StateComponent>(objectId);
	CharacterParameterComponent* characterParameter = world.GetComponent<CharacterParameterComponent>(objectId);
	TransformComponent* transform = world.GetComponent<TransformComponent>(objectId);

	if (!world.GetTransform(objectId) || !velocity || !state || !characterParameter || !transform)
	{
		return;
	}

	// 行動に応じた移動量を求め、対面方向を本体の回転へ反映する。
	const PlayerControlFrameResult result = ExecuteCurrentAction(*state, characterParameter->parameter);
	ApplyFrameResult(*velocity, result);
	ApplyPlayerDirection(*state, *transform);
}

PlayerControlFrameResult PlayerControlSystem::ExecuteCurrentAction(
	const StateComponent& state,
	const CharacterParameterData& parameter)
{
	PlayerControlFrameResult result;

	// プレイヤーの現在向きによって、歩きなどの地上行動方向を決めるための符号。
	int dirIndex = 1;
	if (state.facingDirection == FacingDirection::Left)
	{
		dirIndex = -1;
	}

	// ジャンプの横速度は、実ジャンプ開始時の向きではなくジャンプ入力時の向きを基準に固定する。
	int actionStartDirIndex = 1;
	if (state.actionStartFacingDirection == FacingDirection::Left)
	{
		actionStartDirIndex = -1;
	}

	switch (state.currentActionState)
	{
	case PlayerActionState::FrontWalk:
		// 現在向いている側へ、キャラクターの前歩き速度を設定する。
		result.horizontalVelocity = dirIndex * parameter.forwardWalkSpeed;
		break;

	case PlayerActionState::BackWalk:
		// 現在向いている側の反対へ、キャラクターの後ろ歩き速度を設定する。
		result.horizontalVelocity = -dirIndex * parameter.backwardWalkSpeed;
		break;

	case PlayerActionState::VerticalJumpStartup:
	case PlayerActionState::FrontJumpStartup:
	case PlayerActionState::BackJumpStartup:
		// ジャンプ移行中はまだ地上行動として扱う。
		// この間に攻撃へ上書きできるよう、実ジャンプの初速は入れず足元も滑らせない。
		result.horizontalVelocity = 0.0f;
		result.verticalVelocity = 0.0f;
		result.setVerticalVelocity = true;
		break;

	case PlayerActionState::VerticalJump:
		// Jump に入った最初のフレームだけ上方向の初速を設定する。
		// それ以降の上昇低下や重力は MovementSystem が毎フレーム処理する。
		result.setHorizontalVelocity = false;
		if (state.actionFrame == 0)
		{
			result.verticalVelocity = parameter.jumpInitialVelocity;
			result.setVerticalVelocity = true;
		}
		break;

	case PlayerActionState::FrontJump:
		// Jump に入った最初のフレームだけ上方向の初速を設定する。
		// それ以降の上昇低下や重力は MovementSystem が毎フレーム処理する。
		result.setHorizontalVelocity = false;
		if (state.actionFrame == 0)
		{
			result.verticalVelocity = parameter.jumpInitialVelocity;
			result.horizontalVelocity = parameter.frontJumpHorizontalVelocity * actionStartDirIndex;
			result.setHorizontalVelocity = true;
			result.setVerticalVelocity = true;
		}
		break;

	case PlayerActionState::BackJump:
		// Jump に入った最初のフレームだけ上方向の初速を設定する。
		// それ以降の上昇低下や重力は MovementSystem が毎フレーム処理する。
		result.setHorizontalVelocity = false;
		if (state.actionFrame == 0)
		{
			result.verticalVelocity = parameter.jumpInitialVelocity;
			result.horizontalVelocity = parameter.backJumpHorizontalVelocity * actionStartDirIndex;
			result.setHorizontalVelocity = true;
			result.setVerticalVelocity = true;
		}
		break;

	case PlayerActionState::AirAttack:
	case PlayerActionState::AirHitstun:
		// 空中行動では既存の横速度を引き継ぐ。
		result.setHorizontalVelocity = false;
		break;

	case PlayerActionState::Idle:
	case PlayerActionState::Crouch:
	case PlayerActionState::StandGuard:
	case PlayerActionState::CrouchGuard:
	case PlayerActionState::GroundAttack:
	case PlayerActionState::ThrowStartup:
	case PlayerActionState::ThrowLocked:
	case PlayerActionState::LandingRecovery:
	case PlayerActionState::Hitstun:
	case PlayerActionState::StandGuardstun:
	case PlayerActionState::CrouchGuardstun:
	case PlayerActionState::Down:
	case PlayerActionState::WakeUp:
		// 移動入力による横速度は既定値の0を使う。技の移動キーは移動システムで反映する。
		break;

	case PlayerActionState::Fall:
	default:
		// 落下中はそれまでの横速度を維持する。
		result.setHorizontalVelocity = false;
		break;
	}

	return result;
}

float PlayerControlSystem::GetHorizontalInputFromDirection(int direction)
{
	if (direction == 1 || direction == 4 || direction == 7)
	{
		return -1.0f;
	}

	if (direction == 3 || direction == 6 || direction == 9)
	{
		return 1.0f;
	}

	return 0.0f;
}

void PlayerControlSystem::ApplyFrameResult(
	VelocityComponent& velocity,
	const PlayerControlFrameResult& result)
{
	// 上書き指定のある軸のみ反映し、それ以外は現在の移動量を維持する。
	if (result.setHorizontalVelocity)
	{
		MovementSystem::SetVelocityX(velocity, result.horizontalVelocity);
	}

	if (result.setVerticalVelocity)
	{
		MovementSystem::SetVelocityY(velocity, result.verticalVelocity);
	}
}

void PlayerControlSystem::ApplyPlayerDirection(const StateComponent& state, TransformComponent& transform)
{
	// 論理上の左右を、モデルの基準姿勢に対するY軸回転へ変換する。
	if (state.facingDirection == FacingDirection::Right)
	{
		TransformSystem::SetLocalEulerRotationDegrees(transform, Vector3(0, -90, 0));
	}
	else
	{
		TransformSystem::SetLocalEulerRotationDegrees(transform, Vector3(0, 90, 0));
	}
}
