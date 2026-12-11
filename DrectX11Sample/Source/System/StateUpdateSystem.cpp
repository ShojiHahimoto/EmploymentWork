#include "System/StateUpdateSystem.h"

#include "Component/CharacterAttackDataComponent.h"
#include "Component/CommandBufferComponent.h"
#include "Component/HitBoxComponent.h"
#include "Component/VelocityComponent.h"
#include "Core/World.h"
#include "Data/ThrowData.h"

#include <algorithm>

namespace
{
	constexpr int JumpStartupFrames = 4;
	constexpr int AttackLandingRecoveryFrames = 5;
	// 地上で転ぶ動きも含むダウン時間。
	constexpr int DownFrames = 30;
	// 空中被弾や投げで倒れた後のダウン時間。
	constexpr int AirToDownFrames = 15;
	constexpr int DefaultWakeUpFrames = 20;

	/// <summary>
	/// 任意判定用の Decision が、実際に採用すべき内容を持っているか確認する。
	/// </summary>
	/// <param name="decision">確認する PlayerActionDecision。</param>
	/// <returns>状態遷移、攻撃開始、コマンド消費のいずれかを行うなら true。</returns>
	bool HasExplicitDecision(const PlayerActionDecision& decision)
	{
		return decision.restartAction
			|| decision.consumeCommand
			|| decision.nextActionState != PlayerActionState::Idle;
	}
}

int StateUpdateSystem::GetDownFrames(DownMotionType type)
{
	return type == DownMotionType::Default ? DownFrames : AirToDownFrames;
}

void StateUpdateSystem::Update(World& world)
{
	// プレイヤーだけを対象に、通常の入力を許可して行動を更新する。
	for (GameObject& object : world.GetGameObjects())
	{
		if (object.tag != GameObjectTag::Player)
		{
			continue;
		}

		UpdatePlayerState(world, object.id, true);
	}
}

void StateUpdateSystem::UpdateAfterRoundEnd(World& world, int winner, bool knockOut)
{
	// 決着後は入力を無効にした状態で、両プレイヤーの現在行動を進める。
	for (int side = 0; side < World::BattlePlayerCount; ++side)
	{
		const auto id = world.GetBattlePlayerId(side);
		UpdatePlayerState(world, id, false);
		const auto* state = world.GetComponent<StateComponent>(id);
		if (!knockOut || side == winner || !state)
		{
			continue;
		}

		// 技、拘束、ダウン中は現在の行動を保つ。
		const auto action = state->currentActionState;
		if (IsFinishingAttack(action) || action == PlayerActionState::ThrowLocked
			|| action == PlayerActionState::Down || action == PlayerActionState::AirHitstun)
		{
			continue;
		}

		// KOされた側を接地状態に応じてダウンへ送る。
		StartAction(world, id, {state->isGrounded ? PlayerActionState::Down : PlayerActionState::AirHitstun, true});
		if (auto* velocity = world.GetComponent<VelocityComponent>(id))
		{
			velocity->velocity.x = 0.0f;
			velocity->velocity.z = 0.0f;
		}
	}
}

bool StateUpdateSystem::IsFinishingAttack(PlayerActionState action)
{
	return IsAttackActionState(action) || action == PlayerActionState::ThrowStartup
		|| action == PlayerActionState::LandingRecovery;
}

void StateUpdateSystem::StartAction(World &world, GameObjectId objectId, const PlayerActionDecision &decision)
{
	auto *state = world.GetComponent<StateComponent>(objectId);
	if (!state)
	{
		return;
	}

	ApplyActionState(*state, world.GetComponent<HitBoxComponent>(objectId),
		world.GetComponent<CharacterAttackDataComponent>(objectId),
		world.GetComponent<CommandBufferComponent>(objectId), decision);
}

bool StateUpdateSystem::ReleasesFacingThisFrame(World& world, GameObjectId id)
{
	const auto* state = world.GetComponent<StateComponent>(id);
	if (!state || !state->isGrounded || state->hitstunRequested)
	{
		return false;
	}

	// 向きが固定される行動のうち、通常状態へ復帰し得るものだけ調べる。
	switch (state->currentActionState)
	{
	case PlayerActionState::GroundAttack:
	case PlayerActionState::ThrowStartup:
	case PlayerActionState::Hitstun:
	case PlayerActionState::StandGuardstun:
	case PlayerActionState::CrouchGuardstun:
	case PlayerActionState::WakeUp:
	case PlayerActionState::AirAttack:
		break;
	default:
		return false;
	}

	// 実際のカウンターは変更せず、状態更新で加算した直後の条件を評価する。
	auto next = *state;
	++next.actionFrame;
	if (next.currentActionState == PlayerActionState::AirAttack)
	{
		return DecideAirAttackLanding(next, world.GetComponent<HitBoxComponent>(id),
			world.GetComponent<CharacterAttackDataComponent>(id)).nextActionState == PlayerActionState::Idle;
	}

	return IsActionFinished(next);
}

void StateUpdateSystem::UpdatePlayerState(World& world, GameObjectId objectId, bool allowInput)
{
	StateComponent* state = world.GetComponent<StateComponent>(objectId);
	VelocityComponent* velocity = world.GetComponent<VelocityComponent>(objectId);
	InputHistoryComponent* inputHistory = world.GetComponent<InputHistoryComponent>(objectId);
	CommandBufferComponent* commandBuffer = world.GetComponent<CommandBufferComponent>(objectId);
	HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(objectId);
	CharacterAttackDataComponent* attackData = world.GetComponent<CharacterAttackDataComponent>(objectId);

	// 入力を持たない CPU やデバッグ対象でも、被弾や落下などの状態更新は必要なので入力履歴は任意にする。
	if (!state || !velocity)
	{
		return;
	}

	// このフレームをカウントしてから判定する。下で状態遷移した場合は ApplyActionState が 0 に戻す。
	++state->actionFrame;

	// 入力が無効か履歴がなければ、この更新では未入力として扱う。
	InputHistoryFrame neutralInputFrame;
	const bool hasInputHistory = allowInput && inputHistory
		&& inputHistory->latestFrameIndex >= 0
		&& inputHistory->storedFrameCount > 0;
	const InputHistoryFrame& inputFrame = hasInputHistory
		? inputHistory->frames[inputHistory->latestFrameIndex]
		: neutralInputFrame;

	// 接地中に投げが開始できる行動なら、通常遷移より先に専用入力を判定する。
	const auto* commonThrow = world.GetCommonThrow();
	const auto action = state->currentActionState;
	const bool canStartThrow = action == PlayerActionState::Idle || action == PlayerActionState::FrontWalk
		|| action == PlayerActionState::BackWalk || action == PlayerActionState::Crouch;
	if (commonThrow && state->isGrounded && !state->hitstunRequested && canStartThrow && inputFrame.throwButton.trigger)
	{
		if (attackData)
		{
			// 向きから後ろ側の列を選び、始動時の投げ枠を固定する。
			const int backColumn = state->facingDirection == FacingDirection::Right ? 0 : 2;
			const bool back = (inputFrame.direction - 1) % 3 == backColumn;
			const auto& id = back ? attackData->throws.back : attackData->throws.front;
			if (id.starts_with(back ? "Throw/Back/" : "Throw/Front/") && world.throwSlots.contains(id))
			{
				ApplyActionState(*state, hitBox, attackData, commandBuffer, {PlayerActionState::ThrowStartup, true});
				state->throwSlotId = id;
				state->actionDurationFrames = GetAttackTotalFrames(commonThrow->frame);
				return;
			}
		}
	}

	// 投げ開始を採用しなければ、残りの条件で次の行動を決めて反映する。
	const PlayerActionDecision decision = DecideNextAction(*state, *velocity, inputFrame,
		allowInput ? commandBuffer : nullptr, hitBox, attackData, allowInput);
	ApplyActionState(*state, hitBox, attackData, commandBuffer, decision);
}

PlayerActionDecision StateUpdateSystem::DecideNextAction(
	const StateComponent& state,
	const VelocityComponent& velocity,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer,
	const HitBoxComponent* hitBox,
	const CharacterAttackDataComponent* attackData,
	bool allowInput)
{
	// 新規の被弾要求と、進行中の空中被弾・ダウンからの遷移を先に処理する。
	if (state.hitstunRequested)
	{
		return { PlayerActionState::Hitstun, true };
	}

	if (state.currentActionState == PlayerActionState::AirHitstun)
	{
		return state.isGrounded
			? PlayerActionDecision{ PlayerActionState::Down, true, "", false, -1, DownMotionType::AirToDown }
			: PlayerActionDecision{ PlayerActionState::AirHitstun, false };
	}

	if (state.currentActionState == PlayerActionState::Down && IsActionFinished(state))
	{
		if (!allowInput)
		{
			return { PlayerActionState::Down, false };
		}
		return { PlayerActionState::WakeUp, true };
	}

	if (state.currentActionState == PlayerActionState::WakeUp && IsActionFinished(state))
	{
		return { PlayerActionState::Idle, true };
	}

	// 空中技は攻撃継続よりも着地判定を先に行う。
	if (state.currentActionState == PlayerActionState::AirAttack)
	{
		if (state.isGrounded)
		{
			return DecideAirAttackLanding(state, hitBox, attackData);
		}
	}

	if (IsAttackActionState(state.currentActionState) && !IsActionFinished(state))
	{
		// 決着後は今の技を続け、キャンセルを調べない。
		if (!allowInput)
		{
			return { state.currentActionState, false };
		}

		const PlayerActionDecision cancelDecision = DecideAttackCancelAction(
			state,
			inputFrame,
			commandBuffer,
			hitBox,
			attackData);
		if (HasExplicitDecision(cancelDecision))
		{
			return cancelDecision;
		}

		return { state.currentActionState, false };
	}

	// 掴み拘束は投げシステムへ任せ、始動中は規定フレームまで継続する。
	if (state.currentActionState == PlayerActionState::ThrowLocked)
	{
		return {PlayerActionState::ThrowLocked, false};
	}

	if (state.currentActionState == PlayerActionState::ThrowStartup && !IsActionFinished(state))
	{
		return {PlayerActionState::ThrowStartup, false};
	}

	// ジャンプ準備専用の遷移を処理し、決着後は新たなジャンプを始めない。
	if (IsJumpStartupAction(state.currentActionState))
	{
		if (!allowInput)
		{
			return { PlayerActionState::Idle, true };
		}
		return DecideJumpStartupAction(state, inputFrame, commandBuffer);
	}

	// 未終了の硬直を維持し、それ以外で通常の行動選択へ進む。
	if (IsLockedAction(state.currentActionState)
		&& !IsActionFinished(state))
	{
		return { state.currentActionState, false };
	}

	return DecideNeutralAction(state, velocity, inputFrame, commandBuffer);
}

PlayerActionDecision StateUpdateSystem::DecideAirAttackLanding(
	const StateComponent& state,
	const HitBoxComponent* hitBox,
	const CharacterAttackDataComponent* attackData)
{
	// 技が終了済みならそのまま待機へ戻し、動作中は発生に達した場合だけ着地硬直を入れる。
	if (IsActionFinished(state))
	{
		return { PlayerActionState::Idle, false };
	}

	if (HasCurrentAttackReachedActiveFrame(state, hitBox, attackData))
	{
		return { PlayerActionState::LandingRecovery, true };
	}

	return { PlayerActionState::Idle, false };
}

PlayerActionDecision StateUpdateSystem::DecideAttackCancelAction(
	const StateComponent& state,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer,
	const HitBoxComponent* hitBox,
	const CharacterAttackDataComponent* attackData)
{
	// 実行中の技を取得し、現在フレームがキャンセル可能な区間にあることを確認する。
	if (!hitBox || hitBox->currentAttack.slotId.empty())
	{
		return {};
	}

	const CharacterAssignedAttackData* currentAttack = FindAssignedAttack(attackData, hitBox->currentAttack.slotId);
	if (!currentAttack || !IsAttackCancelWindowActive(currentAttack->attack, state.actionFrame))
	{
		return {};
	}

	// 技へのキャンセルを先に調べ、成立しなければジャンプキャンセルを試す。
	const AttackCancelSettingData& cancelSetting = currentAttack->attack.cancelSetting;
	const PlayerActionDecision attackDecision = DecideBufferedCancelAttack(
		state,
		inputFrame,
		commandBuffer,
		attackData,
		cancelSetting);
	if (HasExplicitDecision(attackDecision))
	{
		return attackDecision;
	}

	return DecideJumpCancelAction(state, inputFrame, cancelSetting);
}

PlayerActionDecision StateUpdateSystem::DecideBufferedAttack(
	const StateComponent& state,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer)
{
	// 選んだ先行入力を、接地状態に合う攻撃開始と候補消費の指示にする。
	std::string bufferedAttackSlotId;
	int commandAcceptedFrame = -1;
	if (!TrySelectBufferedAttack(commandBuffer, state, inputFrame.frameNumber, bufferedAttackSlotId, commandAcceptedFrame))
	{
		return {};
	}

	return {
		state.isGrounded ? PlayerActionState::GroundAttack : PlayerActionState::AirAttack,
		true,
		bufferedAttackSlotId,
		true,
		commandAcceptedFrame
	};
}

PlayerActionDecision StateUpdateSystem::DecideBufferedCancelAttack(
	const StateComponent& state,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer,
	const CharacterAttackDataComponent* attackData,
	const AttackCancelSettingData& cancelSetting)
{
	if (!commandBuffer || !attackData)
	{
		return {};
	}

	// 有効期限と地上・空中条件を満たし、元の技からキャンセルできる候補に絞る。
	const BufferedCommandInput* bestCommand = nullptr;
	for (const BufferedCommandInput& command : commandBuffer->commands)
	{
		if (!command.valid
			|| command.attackSlotId.empty()
			|| command.bufferExpireFrame < inputFrame.frameNumber
			|| !IsBufferedAttackUsableInCurrentState(command.usableState, state))
		{
			continue;
		}

		const CharacterAssignedAttackData* candidateAttack = FindAssignedAttack(attackData, command.attackSlotId);
		if (!candidateAttack || !HasCancelType(cancelSetting, GetAttackCancelType(*candidateAttack)))
		{
			continue;
		}

		// 新しく成立した候補を優先し、同時成立なら優先度で決める。
		if (!bestCommand
			|| command.commandAcceptedFrame > bestCommand->commandAcceptedFrame
			|| (command.commandAcceptedFrame == bestCommand->commandAcceptedFrame
				&& command.priority > bestCommand->priority))
		{
			bestCommand = &command;
		}
	}

	if (!bestCommand)
	{
		return {};
	}

	return {
		state.isGrounded ? PlayerActionState::GroundAttack : PlayerActionState::AirAttack,
		true,
		bestCommand->attackSlotId,
		true,
		bestCommand->commandAcceptedFrame
	};
}

PlayerActionDecision StateUpdateSystem::DecideJumpCancelAction(
	const StateComponent& state,
	const InputHistoryFrame& inputFrame,
	const AttackCancelSettingData& cancelSetting)
{
	// 接地中にジャンプキャンセルが許可される場合のみ、上方向から準備状態を選ぶ。
	if (!state.isGrounded || !HasCancelType(cancelSetting, AttackCancelType::Jump))
	{
		return {};
	}

	if ((inputFrame.direction == 7 && state.facingDirection == FacingDirection::Right)
		|| (inputFrame.direction == 9 && state.facingDirection == FacingDirection::Left))
	{
		return { PlayerActionState::BackJumpStartup, true };
	}
	if (inputFrame.direction == 8)
	{
		return { PlayerActionState::VerticalJumpStartup, true };
	}
	if ((inputFrame.direction == 9 && state.facingDirection == FacingDirection::Right)
		|| (inputFrame.direction == 7 && state.facingDirection == FacingDirection::Left))
	{
		return { PlayerActionState::FrontJumpStartup, true };
	}

	return {};
}

PlayerActionDecision StateUpdateSystem::DecideJumpStartupAction(
	const StateComponent& state,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer)
{
	// 離陸前に技の先行入力を優先し、成立しなければ準備終了時に離陸する。
	PlayerActionDecision attackDecision = DecideBufferedAttack(state, inputFrame, commandBuffer);
	if (attackDecision.consumeCommand)
	{
		return attackDecision;
	}

	if (IsActionFinished(state))
	{
		return { ConvertJumpStartupToJump(state.currentActionState), true };
	}

	return { state.currentActionState, false };
}

PlayerActionDecision StateUpdateSystem::DecideNeutralAction(
	const StateComponent& state,
	const VelocityComponent& velocity,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer)
{
	// 使用可能な先行入力がある場合は、移動入力より先に技を開始する。
	PlayerActionDecision attackDecision = DecideBufferedAttack(state, inputFrame, commandBuffer);
	if (attackDecision.consumeCommand)
	{
		return attackDecision;
	}

	// 接地中の上方向を、向きに応じた前・垂直・後ろのジャンプ準備に変換する。
	if (state.isGrounded
		&& ((inputFrame.direction == 7 && state.facingDirection == FacingDirection::Right)
			|| (inputFrame.direction == 9 && state.facingDirection == FacingDirection::Left)))
	{
		return { PlayerActionState::BackJumpStartup, true };
	}
	if (state.isGrounded && inputFrame.direction == 8)
	{
		return { PlayerActionState::VerticalJumpStartup, true };
	}
	if (state.isGrounded
		&& ((inputFrame.direction == 9 && state.facingDirection == FacingDirection::Right)
			|| (inputFrame.direction == 7 && state.facingDirection == FacingDirection::Left)))
	{
		return { PlayerActionState::FrontJumpStartup, true };
	}

	// 空中では上昇中の行動を維持し、技終了や下降への移行では落下に入る。
	if (!state.isGrounded)
	{
		if (IsAttackActionState(state.currentActionState))
		{
			// ジャンプ初速を再適用せず、落下状態で空中ポーズを再開する。
			return { PlayerActionState::Fall, true };
		}

		return {
			velocity.velocity.y > 0.0f ? state.currentActionState : PlayerActionState::Fall,
			false
		};
	}

	// 接地中は下方向ならしゃがみ、左右なら対面方向を基準に歩き、残りは待機。
	if (HasCrouchDirection(inputFrame.direction))
	{
		return { PlayerActionState::Crouch, false };
	}

	if (HasHorizontalMoveDirection(inputFrame.direction))
	{
		if ((inputFrame.direction == 4 && state.facingDirection == FacingDirection::Left)
			|| (inputFrame.direction == 6 && state.facingDirection == FacingDirection::Right))
		{
			return { PlayerActionState::FrontWalk, false };
		}
		if ((inputFrame.direction == 4 && state.facingDirection == FacingDirection::Right)
			|| (inputFrame.direction == 6 && state.facingDirection == FacingDirection::Left))
		{
			return { PlayerActionState::BackWalk, false };
		}
	}

	return { PlayerActionState::Idle, false };
}

bool StateUpdateSystem::HasCrouchDirection(int direction)
{
	return direction == 1 || direction == 2 || direction == 3;
}

bool StateUpdateSystem::HasHorizontalMoveDirection(int direction)
{
	return direction == 1 || direction == 3
		|| direction == 4 || direction == 6
		|| direction == 7 || direction == 9;
}

bool StateUpdateSystem::IsJumpStartupAction(PlayerActionState actionState)
{
	return actionState == PlayerActionState::VerticalJumpStartup
		|| actionState == PlayerActionState::FrontJumpStartup
		|| actionState == PlayerActionState::BackJumpStartup;
}

PlayerActionState StateUpdateSystem::ConvertJumpStartupToJump(PlayerActionState actionState)
{
	switch (actionState)
	{
	case PlayerActionState::VerticalJumpStartup:
		return PlayerActionState::VerticalJump;
	case PlayerActionState::FrontJumpStartup:
		return PlayerActionState::FrontJump;
	case PlayerActionState::BackJumpStartup:
		return PlayerActionState::BackJump;
	default:
		return PlayerActionState::Fall;
	}
}

bool StateUpdateSystem::TrySelectBufferedAttack(
	const CommandBufferComponent* commandBuffer,
	const StateComponent& state,
	int currentFrameNumber,
	std::string& outAttackSlotId,
	int& outCommandAcceptedFrame)
{
	if (!commandBuffer)
	{
		return false;
	}

	// 現在使える候補から、最も新しいものを選ぶ。同時なら技の優先度で比較する。
	const BufferedCommandInput* bestCommand = nullptr;
	for (const BufferedCommandInput& command : commandBuffer->commands)
	{
		if (!command.valid
			|| command.attackSlotId.empty()
			|| command.bufferExpireFrame < currentFrameNumber
			|| !IsBufferedAttackUsableInCurrentState(command.usableState, state))
		{
			continue;
		}

		if (!bestCommand
			|| command.commandAcceptedFrame > bestCommand->commandAcceptedFrame
			|| (command.commandAcceptedFrame == bestCommand->commandAcceptedFrame
				&& command.priority > bestCommand->priority))
		{
			bestCommand = &command;
		}
	}

	if (!bestCommand)
	{
		return false;
	}

	outAttackSlotId = bestCommand->attackSlotId;
	outCommandAcceptedFrame = bestCommand->commandAcceptedFrame;
	return true;
}

bool StateUpdateSystem::IsBufferedAttackUsableInCurrentState(AttackUsableState usableState, const StateComponent& state)
{
	switch (usableState)
	{
	case AttackUsableState::Ground:
		return state.isGrounded;
	case AttackUsableState::Air:
		return !state.isGrounded;
	default:
		return false;
	}
}

bool StateUpdateSystem::HasCurrentAttackReachedActiveFrame(
	const StateComponent& state,
	const HitBoxComponent* hitBox,
	const CharacterAttackDataComponent* attackData)
{
	if (!hitBox || hitBox->currentAttack.slotId.empty())
	{
		return false;
	}

	const CharacterAssignedAttackData* assignedAttack = FindAssignedAttack(attackData, hitBox->currentAttack.slotId);
	if (!assignedAttack)
	{
		return false;
	}

	const AttackFrameData& frame = assignedAttack->attack.frame;
	return GetAttackActiveFrameCount(frame) > 0
		&& state.actionFrame >= GetAttackActiveStartFrame(frame);
}

const CharacterAssignedAttackData* StateUpdateSystem::FindAssignedAttack(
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

bool StateUpdateSystem::IsAttackActionState(PlayerActionState actionState)
{
	return actionState == PlayerActionState::GroundAttack
		|| actionState == PlayerActionState::AirAttack;
}

bool StateUpdateSystem::IsAttackCancelWindowActive(const AttackData& attack, int actionFrame)
{
	if (!attack.canAttackCancel || attack.cancelSetting.cancelTypes.empty())
	{
		return false;
	}

	const int totalLastFrame = GetAttackTotalFrames(attack.frame) - 1;
	const int startFrame = std::max(0, attack.cancelSetting.startFrame);
	const int endFrame = std::min(std::max(startFrame, attack.cancelSetting.endFrame), totalLastFrame);
	return startFrame <= totalLastFrame
		&& actionFrame >= startFrame
		&& actionFrame <= endFrame;
}

bool StateUpdateSystem::HasCancelType(const AttackCancelSettingData& cancelSetting, AttackCancelType cancelType)
{
	return cancelType != AttackCancelType::Unknown
		&& std::find(cancelSetting.cancelTypes.begin(), cancelSetting.cancelTypes.end(), cancelType) != cancelSetting.cancelTypes.end();
}

AttackCancelType StateUpdateSystem::GetAttackCancelType(const CharacterAssignedAttackData& attack)
{
	switch (attack.attack.attackKind)
	{
	case AttackKind::Normal:
		return AttackCancelType::Normal;
	case AttackKind::Special:
		return AttackCancelType::Special;
	default:
		return AttackCancelType::Unknown;
	}
}

bool StateUpdateSystem::IsLockedAction(PlayerActionState actionState)
{
	return IsAttackActionState(actionState)
		|| actionState == PlayerActionState::LandingRecovery
		|| actionState == PlayerActionState::Hitstun
		|| actionState == PlayerActionState::StandGuardstun
		|| actionState == PlayerActionState::CrouchGuardstun
		|| actionState == PlayerActionState::AirHitstun
		|| actionState == PlayerActionState::Down
		|| actionState == PlayerActionState::WakeUp;
}

bool StateUpdateSystem::IsActionFinished(const StateComponent& state)
{
	switch (state.currentActionState)
	{
	case PlayerActionState::VerticalJumpStartup:
	case PlayerActionState::FrontJumpStartup:
	case PlayerActionState::BackJumpStartup:
		return state.actionFrame >= JumpStartupFrames;
	case PlayerActionState::GroundAttack:
	case PlayerActionState::AirAttack:
	case PlayerActionState::ThrowStartup:
		return state.actionDurationFrames <= 0 || state.actionFrame >= state.actionDurationFrames;
	case PlayerActionState::LandingRecovery:
		return state.actionFrame >= AttackLandingRecoveryFrames;
	case PlayerActionState::Hitstun:
		return state.actionFrame >= state.hitstunDurationFrames;
	case PlayerActionState::StandGuardstun:
	case PlayerActionState::CrouchGuardstun:
		return state.actionFrame >= state.guardstunDurationFrames;
	case PlayerActionState::AirHitstun:
		return false;
	case PlayerActionState::Down:
	case PlayerActionState::WakeUp:
		return state.actionDurationFrames <= 0 || state.actionFrame >= state.actionDurationFrames;
	default:
		return true;
	}
}

int StateUpdateSystem::CalculateAttackTotalFrames(
	const CharacterAttackDataComponent* attackData,
	const std::string& attackSlotId)
{
	if (!attackData || attackSlotId.empty())
	{
		return 0;
	}

	for (const CharacterAssignedAttackData& assignedAttack : attackData->attacks)
	{
		if (assignedAttack.slotId != attackSlotId)
		{
			continue;
		}

		return GetAttackTotalFrames(assignedAttack.attack.frame);
	}

	return 0;
}

CameraYFollowMode StateUpdateSystem::DecideCameraYFollowMode(
	PlayerActionState nextActionState,
	bool isGrounded,
	CameraYFollowMode previousMode)
{
	switch (nextActionState)
	{
	case PlayerActionState::VerticalJump:
	case PlayerActionState::FrontJump:
	case PlayerActionState::BackJump:
		return CameraYFollowMode::NaturalJump;
	default:
		break;
	}

	if (isGrounded)
	{
		return CameraYFollowMode::None;
	}

	switch (nextActionState)
	{
	case PlayerActionState::Fall:
	case PlayerActionState::AirAttack:
	case PlayerActionState::Hitstun:
		// 通常ジャンプから落下、空中攻撃、通常被弾へ移った場合はカメラ追従を維持する。
		return previousMode == CameraYFollowMode::NaturalJump
			? CameraYFollowMode::NaturalJump
			: CameraYFollowMode::None;
	default:
		return CameraYFollowMode::None;
	}
}

void StateUpdateSystem::ApplyActionState(
	StateComponent& state,
	HitBoxComponent* hitBox,
	const CharacterAttackDataComponent* attackData,
	CommandBufferComponent* commandBuffer,
	const PlayerActionDecision& decision)
{
	// 行動の切り替えと明示的な再開始のときだけ、開始方向とフレーム管理を更新する。
	const bool actionChanged = state.currentActionState != decision.nextActionState || decision.restartAction;
	if (actionChanged)
	{
		const PlayerActionState previousActionState = state.currentActionState;
		const FacingDirection previousActionStartFacingDirection = state.actionStartFacingDirection;
		const CameraYFollowMode previousCameraYFollowMode = state.cameraYFollowMode;
		const bool isJumpStartupToJump = IsJumpStartupAction(previousActionState)
			&& ConvertJumpStartupToJump(previousActionState) == decision.nextActionState;

		state.currentActionState = decision.nextActionState;
		state.actionStartFacingDirection = isJumpStartupToJump
			? previousActionStartFacingDirection
			: state.facingDirection;
		state.cameraYFollowMode = DecideCameraYFollowMode(
			state.currentActionState,
			state.isGrounded,
			previousCameraYFollowMode);
		state.downMotionType = decision.downMotionType;
		state.actionFrame = 0;
		state.actionDurationFrames = 0;

		// 攻撃では選んだ技の長さと判定スロットを設定し、使った先行入力を消費する。
		const bool isAttackState = IsAttackActionState(state.currentActionState);
		if (isAttackState)
		{
			const std::string attackSlotId = decision.attackSlotId.empty() ? "AttackA" : decision.attackSlotId;
			state.actionDurationFrames = CalculateAttackTotalFrames(attackData, attackSlotId);

			if (hitBox)
			{
				hitBox->currentAttack.slotId = attackSlotId;
				hitBox->currentAttack.hasHit = false;
			}

			ConsumeBufferedCommand(commandBuffer, decision);
		}
		else if (state.currentActionState == PlayerActionState::LandingRecovery)
		{
			state.actionDurationFrames = AttackLandingRecoveryFrames;
			if (hitBox)
			{
				hitBox->currentAttack.slotId.clear();
				hitBox->currentAttack.hasHit = false;
			}
		}
		else if (state.currentActionState == PlayerActionState::Down)
		{
			state.actionDurationFrames = GetDownFrames(state.downMotionType);
			if (hitBox)
			{
				hitBox->currentAttack.slotId.clear();
				hitBox->currentAttack.hasHit = false;
			}
		}
		else if (state.currentActionState == PlayerActionState::WakeUp)
		{
			state.actionDurationFrames = DefaultWakeUpFrames;
			if (hitBox)
			{
				hitBox->currentAttack.slotId.clear();
				hitBox->currentAttack.hasHit = false;
			}
		}
		else if (hitBox)
		{
			hitBox->currentAttack.slotId.clear();
			hitBox->currentAttack.hasHit = false;
		}
	}

	state.hitstunRequested = false;
}

void StateUpdateSystem::ConsumeBufferedCommand(
	CommandBufferComponent* commandBuffer,
	const PlayerActionDecision& decision)
{
	if (!commandBuffer || !decision.consumeCommand)
	{
		return;
	}

	// スロットと成立フレームの両方が一致する、今回採用した候補だけを消す。
	for (BufferedCommandInput& command : commandBuffer->commands)
	{
		if (command.valid
			&& command.attackSlotId == decision.attackSlotId
			&& command.commandAcceptedFrame == decision.commandAcceptedFrame)
		{
			command = BufferedCommandInput{};
			return;
		}
	}
}
