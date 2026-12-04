#include "System/StateUpdateSystem.h"

#include "Component/CharacterAttackDataComponent.h"
#include "Component/CharacterParameterComponent.h"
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

/// <summary>ダウンの種類に応じた起き上がりまでの時間を返す。</summary>
/// <param name="type">ダウンへ入るときの種類。</param>
/// <returns>ダウン状態を維持するフレーム数。</returns>
int StateUpdateSystem::GetDownFrames(DownMotionType type)
{
	return type == DownMotionType::Default ? DownFrames : AirToDownFrames;
}

void StateUpdateSystem::Update(World& world)
{
	for (GameObject& object : world.GetGameObjects())
	{
		if (object.tag != GameObjectTag::Player)
		{
			continue;
		}

		UpdatePlayerState(world, object.id, true);
	}
}

/// <summary>決着時点の行動を、新規入力と技キャンセルなしで進める。</summary>
/// <param name="world">対象の対戦World。</param>
/// <param name="winner">勝者側。引き分けの場合は-1。</param>
/// <param name="knockOut">HPによる決着の場合はtrue。</param>
void StateUpdateSystem::UpdateAfterRoundEnd(World& world, int winner, bool knockOut)
{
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

/// <summary>決着後に終了を待つ技と着地硬直を判定する。</summary>
/// <param name="action">現在の行動。</param>
/// <returns>勝利演出で上書きせずに進める行動ならtrue。</returns>
bool StateUpdateSystem::IsFinishingAttack(PlayerActionState action)
{
	return IsAttackActionState(action) || action == PlayerActionState::ThrowStartup
		|| action == PlayerActionState::LandingRecovery;
}

/// <summary>外部で確定した行動を通常の状態遷移と同じ処理で開始する。</summary>
/// <param name="world">対象プレイヤーが存在する World。</param>
/// <param name="objectId">行動を開始するプレイヤー。</param>
/// <param name="decision">開始する行動と技スロット。</param>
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

/// <summary>
/// 1体の Player について、入力履歴と現在状態から今フレームの PlayerActionState を確定する。
/// </summary>
/// <param name="world">対象 Component を取得する World。</param>
/// <param name="objectId">状態を更新する Player GameObject の ID。</param>
/// <param name="allowInput">今の入力と先行入力で行動を開始できる場合はtrue。</param>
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

	InputHistoryFrame neutralInputFrame;
	const bool hasInputHistory = allowInput && inputHistory
		&& inputHistory->latestFrameIndex >= 0
		&& inputHistory->storedFrameCount > 0;
	const InputHistoryFrame& inputFrame = hasInputHistory
		? inputHistory->frames[inputHistory->latestFrameIndex]
		: neutralInputFrame;

	const auto* commonThrow = world.GetCommonThrow();
	const auto action = state->currentActionState;
	const bool canStartThrow = action == PlayerActionState::Idle || action == PlayerActionState::FrontWalk
		|| action == PlayerActionState::BackWalk || action == PlayerActionState::Crouch;
	if (commonThrow && state->isGrounded && !state->hitstunRequested && canStartThrow && inputFrame.throwButton.trigger)
	{
		const auto* character = world.GetComponent<CharacterParameterComponent>(objectId);
		if (character)
		{
			// 向きから後ろ側の列を選び、始動時の投げ枠を固定する。
			const int backColumn = state->facingDirection == FacingDirection::Right ? 0 : 2;
			const bool back = (inputFrame.direction - 1) % 3 == backColumn;
			const auto& id = back ? character->parameter.backThrowSlotId : character->parameter.frontThrowSlotId;
			if (id.starts_with(back ? "Throw/Back/" : "Throw/Front/") && world.throwSlots.contains(id))
			{
				ApplyActionState(*state, hitBox, attackData, commandBuffer, {PlayerActionState::ThrowStartup, true});
				state->throwSlotId = id;
				state->actionDurationFrames = GetAttackTotalFrames(commonThrow->frame);
				return;
			}
		}
	}

	const PlayerActionDecision decision = DecideNextAction(*state, *velocity, inputFrame,
		allowInput ? commandBuffer : nullptr, hitBox, attackData, allowInput);
	ApplyActionState(*state, hitBox, attackData, commandBuffer, decision);
}

/// <summary>
/// 被弾、攻撃キャンセル、キャンセル不可行動、通常入力の優先順で次に採用する行動を決める。
/// </summary>
/// <param name="state">現在の Player 状態。</param>
/// <param name="velocity">空中上昇・落下の判定に使う VelocityComponent。</param>
/// <param name="inputFrame">今フレームの入力履歴。</param>
/// <param name="commandBuffer">入力履歴から成立済みのコマンド候補。</param>
/// <param name="hitBox">現在実行中の攻撃スロットを確認する HitBoxComponent。</param>
/// <param name="attackData">攻撃発生フレームを確認する CharacterAttackDataComponent。</param>
/// <param name="allowInput">入力による行動開始と技キャンセルを許可する場合はtrue。</param>
/// <returns>次の PlayerActionState と、同じ状態を最初からやり直すかどうか。</returns>
PlayerActionDecision StateUpdateSystem::DecideNextAction(
	const StateComponent& state,
	const VelocityComponent& velocity,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer,
	const HitBoxComponent* hitBox,
	const CharacterAttackDataComponent* attackData,
	bool allowInput)
{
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

	if (state.currentActionState == PlayerActionState::ThrowLocked)
	{
		return {PlayerActionState::ThrowLocked, false};
	}

	if (state.currentActionState == PlayerActionState::ThrowStartup && !IsActionFinished(state))
	{
		return {PlayerActionState::ThrowStartup, false};
	}

	if (IsJumpStartupAction(state.currentActionState))
	{
		if (!allowInput)
		{
			return { PlayerActionState::Idle, true };
		}
		return DecideJumpStartupAction(state, inputFrame, commandBuffer);
	}

	if (IsLockedAction(state.currentActionState)
		&& !IsActionFinished(state))
	{
		return { state.currentActionState, false };
	}

	return DecideNeutralAction(state, velocity, inputFrame, commandBuffer);
}

/// <summary>
/// 空中攻撃中に接地した場合、発生前なら硬直なし、発生以降なら着地硬直へ遷移する。
/// </summary>
/// <param name="state">現在の AirAttack 状態と actionFrame。</param>
/// <param name="hitBox">現在実行中の攻撃スロットを持つ HitBoxComponent。</param>
/// <param name="attackData">発生フレームを確認する CharacterAttackDataComponent。</param>
/// <returns>Idle または LandingRecovery への遷移 Decision。</returns>
PlayerActionDecision StateUpdateSystem::DecideAirAttackLanding(
	const StateComponent& state,
	const HitBoxComponent* hitBox,
	const CharacterAttackDataComponent* attackData)
{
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

/// <summary>
/// 現在攻撃中の技データと入力候補から、攻撃キャンセルで採用する行動を決める。
/// </summary>
/// <param name="state">現在の攻撃状態と actionFrame を持つ StateComponent。</param>
/// <param name="inputFrame">今フレームの入力履歴。</param>
/// <param name="commandBuffer">攻撃入力から作られた先行入力候補。</param>
/// <param name="hitBox">現在実行中の攻撃スロットを持つ HitBoxComponent。</param>
/// <param name="attackData">現在技と次候補技を検索する CharacterAttackDataComponent。</param>
/// <returns>キャンセル成立時の Decision。成立しない場合は空 Decision。</returns>
PlayerActionDecision StateUpdateSystem::DecideAttackCancelAction(
	const StateComponent& state,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer,
	const HitBoxComponent* hitBox,
	const CharacterAttackDataComponent* attackData)
{
	if (!hitBox || hitBox->currentAttack.slotId.empty())
	{
		return {};
	}

	const CharacterAssignedAttackData* currentAttack = FindAssignedAttack(attackData, hitBox->currentAttack.slotId);
	if (!currentAttack || !IsAttackCancelWindowActive(currentAttack->attack, state.actionFrame))
	{
		return {};
	}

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

/// <summary>
/// CommandBufferComponent から攻撃候補を選び、地上/空中の攻撃 ActionState へ変換する。
/// </summary>
/// <param name="state">接地状態を持つ StateComponent。</param>
/// <param name="inputFrame">現在フレーム番号を持つ入力履歴。</param>
/// <param name="commandBuffer">攻撃入力から作られた先行入力候補。</param>
/// <returns>攻撃候補があれば攻撃 Decision。なければ Idle の空 Decision。</returns>
PlayerActionDecision StateUpdateSystem::DecideBufferedAttack(
	const StateComponent& state,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer)
{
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

/// <summary>
/// キャンセル可能な攻撃候補だけを CommandBufferComponent から選ぶ。
/// </summary>
/// <param name="state">接地状態を持つ StateComponent。</param>
/// <param name="inputFrame">現在フレーム番号を持つ入力履歴。</param>
/// <param name="commandBuffer">攻撃入力から作られた先行入力候補。</param>
/// <param name="attackData">候補 slotId から技種別を確認する CharacterAttackDataComponent。</param>
/// <param name="cancelSetting">現在技が許可しているキャンセル設定。</param>
/// <returns>キャンセル可能な攻撃候補があれば攻撃 Decision。なければ空 Decision。</returns>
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

/// <summary>
/// Jump Cancel が許可されている時に、方向入力からジャンプ移行状態を選ぶ。
/// </summary>
/// <param name="state">接地状態と向きを持つ StateComponent。</param>
/// <param name="inputFrame">今フレームの方向入力。</param>
/// <param name="cancelSetting">現在技が許可しているキャンセル設定。</param>
/// <returns>Jump Cancel 成立時の Decision。成立しない場合は空 Decision。</returns>
PlayerActionDecision StateUpdateSystem::DecideJumpCancelAction(
	const StateComponent& state,
	const InputHistoryFrame& inputFrame,
	const AttackCancelSettingData& cancelSetting)
{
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

/// <summary>
/// ジャンプ移行中の状態を処理し、攻撃入力があれば地上攻撃で上書きする。
/// </summary>
/// <param name="state">現在の JumpStartup 状態と actionFrame を持つ StateComponent。</param>
/// <param name="inputFrame">今フレームの入力履歴。</param>
/// <param name="commandBuffer">先行入力として保存された攻撃候補。</param>
/// <returns>攻撃、実ジャンプ、または JumpStartup 継続の Decision。</returns>
PlayerActionDecision StateUpdateSystem::DecideJumpStartupAction(
	const StateComponent& state,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer)
{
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

/// <summary>
/// キャンセル不可などの制限がない時に、入力と接地状態から通常行動を選ぶ。
/// </summary>
/// <param name="state">接地状態などを確認する StateComponent。</param>
/// <param name="velocity">空中時の上昇・落下を確認する VelocityComponent。</param>
/// <param name="inputFrame">今フレームの入力履歴。</param>
/// <param name="commandBuffer">攻撃入力から作られた先行入力候補。</param>
/// <returns>通常状態から採用する PlayerActionState。</returns>
PlayerActionDecision StateUpdateSystem::DecideNeutralAction(
	const StateComponent& state,
	const VelocityComponent& velocity,
	const InputHistoryFrame& inputFrame,
	const CommandBufferComponent* commandBuffer)
{
	PlayerActionDecision attackDecision = DecideBufferedAttack(state, inputFrame, commandBuffer);
	if (attackDecision.consumeCommand)
	{
		return attackDecision;
	}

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

	if (!state.isGrounded)
	{
		if (IsAttackActionState(state.currentActionState))
		{
			// Resume the jump loop without applying jump launch velocity again.
			return { PlayerActionState::Fall, true };
		}

		return {
			velocity.velocity.y > 0.0f ? state.currentActionState : PlayerActionState::Fall,
			false
		};
	}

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

/// <summary>
/// テンキー方向がしゃがみ入力を含むか判定する。
/// </summary>
/// <param name="direction">判定するテンキー方向。</param>
/// <returns>1 / 2 / 3 の下方向成分を含む入力なら true。</returns>
bool StateUpdateSystem::HasCrouchDirection(int direction)
{
	return direction == 1 || direction == 2 || direction == 3;
}

/// <summary>
/// テンキー方向が横移動を含むか判定する。
/// </summary>
/// <param name="direction">判定するテンキー方向。</param>
/// <returns>左または右入力を含んでいれば true。</returns>
bool StateUpdateSystem::HasHorizontalMoveDirection(int direction)
{
	return direction == 1 || direction == 3
		|| direction == 4 || direction == 6
		|| direction == 7 || direction == 9;
}

/// <summary>
/// 指定 ActionState がジャンプ移行フレーム中か判定する。
/// </summary>
/// <param name="actionState">判定する PlayerActionState。</param>
/// <returns>いずれかの JumpStartup 状態なら true。</returns>
bool StateUpdateSystem::IsJumpStartupAction(PlayerActionState actionState)
{
	return actionState == PlayerActionState::VerticalJumpStartup
		|| actionState == PlayerActionState::FrontJumpStartup
		|| actionState == PlayerActionState::BackJumpStartup;
}

/// <summary>
/// ジャンプ移行 ActionState を、対応する実ジャンプ ActionState に変換する。
/// </summary>
/// <param name="actionState">変換元の JumpStartup 状態。</param>
/// <returns>対応する Jump 状態。JumpStartup 以外の場合は Fall。</returns>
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

/// <summary>
/// CommandBufferComponent 内の有効な攻撃候補から、新しいものを優先して 1 つ選ぶ。
/// </summary>
/// <param name="commandBuffer">検索対象の先行入力候補。</param>
/// <param name="state">発動条件の地上/空中判定に使う現在状態。</param>
/// <param name="currentFrameNumber">今フレームの入力履歴番号。</param>
/// <param name="outAttackSlotId">選ばれた攻撃スロット ID の書き込み先。</param>
/// <param name="outCommandAcceptedFrame">選ばれたコマンド成立フレームの書き込み先。</param>
/// <returns>実行できる攻撃候補があれば true。</returns>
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

/// <summary>
/// 先行入力候補が、実行する瞬間の地上/空中状態に合っているか確認する。
/// </summary>
/// <param name="usableState">攻撃データ側で指定された発動可能状態。</param>
/// <param name="state">現在の Player 状態。</param>
/// <returns>今の状態で発動できるなら true。</returns>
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

/// <summary>
/// 現在の攻撃が、発生フレーム以降まで進んでいるか確認する。
/// </summary>
/// <param name="state">現在の actionFrame を持つ StateComponent。</param>
/// <param name="hitBox">現在実行中の攻撃スロットを持つ HitBoxComponent。</param>
/// <param name="attackData">スロットから AttackData を探す CharacterAttackDataComponent。</param>
/// <returns>発生中または後隙中なら true。技データが見つからない場合は false。</returns>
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

/// <summary>
/// CharacterAttackDataComponent から指定 slotId の技データを探す。
/// </summary>
/// <param name="attackData">検索対象の CharacterAttackDataComponent。</param>
/// <param name="attackSlotId">検索する攻撃スロット ID。</param>
/// <returns>見つかった技データ。存在しない場合は nullptr。</returns>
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

/// <summary>
/// 指定 ActionState が攻撃中の状態か判定する。
/// </summary>
/// <param name="actionState">判定する PlayerActionState。</param>
/// <returns>地上攻撃または空中攻撃なら true。</returns>
bool StateUpdateSystem::IsAttackActionState(PlayerActionState actionState)
{
	return actionState == PlayerActionState::GroundAttack
		|| actionState == PlayerActionState::AirAttack;
}

/// <summary>
/// 現在技が指定 actionFrame でキャンセル可能か確認する。
/// </summary>
/// <param name="attack">現在実行中の技データ。</param>
/// <param name="actionFrame">攻撃ボタンを押したフレームを 0 とする内部経過フレーム。</param>
/// <returns>キャンセル設定が有効で、現在フレームが範囲内なら true。</returns>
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

/// <summary>
/// キャンセル設定に指定種別が含まれているか確認する。
/// </summary>
/// <param name="cancelSetting">確認するキャンセル設定。</param>
/// <param name="cancelType">探すキャンセル種別。</param>
/// <returns>指定種別が許可されていれば true。</returns>
bool StateUpdateSystem::HasCancelType(const AttackCancelSettingData& cancelSetting, AttackCancelType cancelType)
{
	return cancelType != AttackCancelType::Unknown
		&& std::find(cancelSetting.cancelTypes.begin(), cancelSetting.cancelTypes.end(), cancelType) != cancelSetting.cancelTypes.end();
}

/// <summary>
/// 次に出そうとしている技データから、キャンセル種別を取得する。
/// </summary>
/// <param name="attack">候補技の割り当てデータ。</param>
/// <returns>通常技なら Normal、必殺技なら Special。不明な場合は Unknown。</returns>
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

/// <summary>
/// 指定 ActionState が、終了またはキャンセルまで他行動へ移れない状態か判定する。
/// </summary>
/// <param name="actionState">判定する PlayerActionState。</param>
/// <returns>キャンセル不可管理が必要な状態なら true。</returns>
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

/// <summary>
/// 現在の ActionState が持続時間を終えているか確認する。
/// </summary>
/// <param name="state">ActionState と actionFrame を持つ StateComponent。</param>
/// <returns>行動が終了していれば true。</returns>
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

/// <summary>
/// 指定攻撃スロットから、攻撃全体の総フレーム数を計算する。
/// </summary>
/// <param name="attackData">キャラクターに割り当てられた技データ。</param>
/// <param name="attackSlotId">実行する攻撃 slotId。</param>
/// <returns>発生フレーム番号、持続、後隙から計算した総フレーム数。取得できない場合は 0。</returns>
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

/// <summary>
/// 行動遷移後に、バトルカメラが Player の Y 移動を追うべきかを決める。
/// </summary>
/// <param name="nextActionState">遷移後の PlayerActionState。</param>
/// <param name="isGrounded">遷移時点で接地している場合は true。</param>
/// <param name="previousMode">遷移前に保持していたカメラ Y 追従モード。</param>
/// <returns>遷移後に StateComponent へ保存する CameraYFollowMode。</returns>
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

/// <summary>
/// 決定した ActionState を StateComponent に反映し、必要なら actionFrame を 0 に戻す。
/// </summary>
/// <param name="state">更新する StateComponent。</param>
/// <param name="hitBox">攻撃開始時に currentAttack を更新する HitBoxComponent。</param>
/// <param name="attackData">攻撃開始時に合計フレームを取得する CharacterAttackDataComponent。</param>
/// <param name="commandBuffer">採用済みコマンドを消費する CommandBufferComponent。</param>
/// <param name="decision">採用する ActionState と再開始フラグ。</param>
void StateUpdateSystem::ApplyActionState(
	StateComponent& state,
	HitBoxComponent* hitBox,
	const CharacterAttackDataComponent* attackData,
	CommandBufferComponent* commandBuffer,
	const PlayerActionDecision& decision)
{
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

/// <summary>
/// 採用したコマンド候補を CommandBufferComponent から消す。
/// </summary>
/// <param name="commandBuffer">消費対象の CommandBufferComponent。</param>
/// <param name="decision">採用した攻撃スロットと成立フレームを持つ決定情報。</param>
void StateUpdateSystem::ConsumeBufferedCommand(
	CommandBufferComponent* commandBuffer,
	const PlayerActionDecision& decision)
{
	if (!commandBuffer || !decision.consumeCommand)
	{
		return;
	}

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
