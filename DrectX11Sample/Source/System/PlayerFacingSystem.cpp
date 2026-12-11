#include "System/PlayerFacingSystem.h"

#include "Component/TransformComponent.h"
#include "System/TransformSystem.h"
#include "System/StateUpdateSystem.h"
#include "Core/World.h"

void PlayerFacingSystem::Update(World& world, bool beforeStateUpdate)
{
	// 登録済みの対戦枠だけ、個別の向き更新に渡す。
	for (int playerIndex = 0; playerIndex < World::BattlePlayerCount; ++playerIndex)
	{
		const GameObjectId objectId = world.GetBattlePlayerId(playerIndex);
		if (objectId == INVALID_GAME_OBJECT_ID)
		{
			continue;
		}

		UpdatePlayerFacing(world, objectId, beforeStateUpdate);
	}
}

void PlayerFacingSystem::UpdateAfterLanding(World& world, GameObjectId objectId)
{
	// 状態更新は済んでいるため、接地確定後の現在状態だけで判断する。
	UpdatePlayerFacing(world, objectId, false);
}

void PlayerFacingSystem::UpdatePlayerFacing(World& world, GameObjectId objectId, bool beforeStateUpdate)
{
	// 状態と座標を取得し、振り向けない行動では現在の向きを維持する。
	StateComponent* state = world.GetComponent<StateComponent>(objectId);
	const TransformComponent* transform = world.GetTransform(objectId);
	if (!state || !transform)
	{
		return;
	}

	// 通常の許可状態に加え、フレーム先頭での判定は直後に固定が解ける行動も対象にする。
	if (!ShouldUpdateFacing(*state)
		&& !(beforeStateUpdate && StateUpdateSystem::ReleasesFacingThisFrame(world, objectId)))
	{
		return;
	}

	ApplyFacingFromOpponent(world, objectId, *state, *transform);
}

bool PlayerFacingSystem::ShouldUpdateFacing(const StateComponent& state)
{
	// 足が地面から離れている間は、行動にかかわらず振り向かない。
	if (!state.isGrounded)
	{
		return false;
	}

	// 接地中も、待機・移動など下記の行動に限って振り向きを許可する。
	if (state.currentActionState == PlayerActionState::Idle
		|| state.currentActionState == PlayerActionState::Crouch
		|| state.currentActionState == PlayerActionState::StandGuard
		|| state.currentActionState == PlayerActionState::CrouchGuard
		|| state.currentActionState == PlayerActionState::FrontWalk
		|| state.currentActionState == PlayerActionState::BackWalk
		|| state.currentActionState == PlayerActionState::VerticalJumpStartup
		|| state.currentActionState == PlayerActionState::FrontJumpStartup
		|| state.currentActionState == PlayerActionState::BackJumpStartup
		|| state.currentActionState == PlayerActionState::VerticalJump
		|| state.currentActionState == PlayerActionState::FrontJump
		|| state.currentActionState == PlayerActionState::BackJump
		|| state.currentActionState == PlayerActionState::Fall
		|| state.currentActionState == PlayerActionState::LandingRecovery)
	{
		return true;
	}
	return false;
}

void PlayerFacingSystem::ApplyFacingFromOpponent(
	World& world,
	GameObjectId objectId,
	StateComponent& state,
	const TransformComponent& transform)
{
	// 相手の座標がなければ比較できないため、現在の向きを維持する。
	const GameObjectId opponentId = world.GetOpponentBattlePlayerId(objectId);
	const TransformComponent* opponentTransform = world.GetTransform(opponentId);
	if (!opponentTransform)
	{
		return;
	}

	// X座標の大小で向きを決める。同じ位置では向きを上書きしない。
	const float selfX = TransformSystem::GetLocalPosition(transform).x;
	const float opponentX = TransformSystem::GetLocalPosition(*opponentTransform).x;
	if (selfX < opponentX)
	{
		state.facingDirection = FacingDirection::Right;
	}
	else if (selfX > opponentX)
	{
		state.facingDirection = FacingDirection::Left;
	}
}
