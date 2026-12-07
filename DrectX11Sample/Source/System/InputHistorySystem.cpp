#include "System/InputHistorySystem.h"

#include "Component/StateComponent.h"
#include "Input/InputSystem.h"
#include "Core/World.h"

#include <algorithm>
#include <cstddef>
#include <cmath>

using namespace DirectX::SimpleMath;

void InputHistorySystem::Update(World& world)
{
	// 登録済みの対戦枠を順に処理し、枠番号をそのまま入力の取得に使う。
	for (int playerIndex = 0; playerIndex < World::BattlePlayerCount; ++playerIndex)
	{
		const GameObjectId objectId = world.GetBattlePlayerId(playerIndex);
		if (objectId == INVALID_GAME_OBJECT_ID)
		{
			continue;
		}

		UpdateInputHistory(world, objectId, playerIndex);
	}
}

void InputHistorySystem::UpdateInputHistory(World& world, GameObjectId objectId, int playerIndex)
{
	InputHistoryComponent* inputHistory = world.GetComponent<InputHistoryComponent>(objectId);
	if (!inputHistory)
	{
		return;
	}

	// 対戦枠で解決済みの入力と、方向の解釈に使う現在の向きを取得する。
	const Input::PlayerInputState& inputState = Input::InputSystem::GetPlayerInputState(playerIndex);
	const StateComponent* state = world.GetComponent<StateComponent>(objectId);
	const FacingDirection facingDirection = state ? state->facingDirection : FacingDirection::Right;

	// 直前の記録を参照し、リングバッファの次の書き込み位置を決める。
	const InputHistoryFrame* previousFrame = nullptr;
	if (inputHistory->latestFrameIndex >= 0 && inputHistory->storedFrameCount > 0)
	{
		previousFrame = &inputHistory->frames[inputHistory->latestFrameIndex];
	}

	const int writeIndex = inputHistory->latestFrameIndex < 0
		? 0
		: (inputHistory->latestFrameIndex + 1) % InputHistoryComponent::HistoryFrameCount;

	// 今フレームの記録と表示履歴を作り、最新位置と通し番号を更新する。
	inputHistory->frames[writeIndex] = BuildHistoryFrame(
		inputState,
		facingDirection,
		inputHistory->nextFrameNumber,
		previousFrame);
	UpdateDisplayHistory(*inputHistory, inputHistory->frames[writeIndex]);
	inputHistory->latestFrameIndex = writeIndex;
	inputHistory->storedFrameCount = std::min(
		inputHistory->storedFrameCount + 1,
		InputHistoryComponent::HistoryFrameCount);
	++inputHistory->nextFrameNumber;
}

InputHistoryFrame InputHistorySystem::BuildHistoryFrame(
	const Input::PlayerInputState& inputState,
	FacingDirection facingDirection,
	int frameNumber,
	const InputHistoryFrame* previousFrame)
{
	InputHistoryFrame frame;
	frame.frameNumber = frameNumber;
	frame.facingDirection = facingDirection;

	// 現在と直前の移動軸をテンキー方向に変換する。
	const Input::InputActionState& move =
		inputState.actions[static_cast<size_t>(Input::InputActionId::Move)];

	frame.direction = ConvertMoveAxisToDirection(move.value.axis);
	const int previousDirection = ConvertMoveAxisToDirection(move.previousValue.axis);

	// 技判定用に個別ボタンを記録し、攻撃4種を状態別のマスクにもまとめる。
	frame.attackA = CopyButtonState(inputState.actions[static_cast<size_t>(Input::InputActionId::AttackA)]);
	frame.attackB = CopyButtonState(inputState.actions[static_cast<size_t>(Input::InputActionId::AttackB)]);
	frame.attackX = CopyButtonState(inputState.actions[static_cast<size_t>(Input::InputActionId::AttackX)]);
	frame.attackY = CopyButtonState(inputState.actions[static_cast<size_t>(Input::InputActionId::AttackY)]);
	frame.throwButton = CopyButtonState(inputState.actions[static_cast<size_t>(Input::InputActionId::Throw)]);
	frame.attackTriggerMask = BuildAttackMask(frame.attackA, frame.attackB, frame.attackX, frame.attackY, &InputButtonHistoryState::trigger);
	frame.attackPressMask = BuildAttackMask(frame.attackA, frame.attackB, frame.attackX, frame.attackY, &InputButtonHistoryState::press);
	frame.attackReleaseMask = BuildAttackMask(frame.attackA, frame.attackB, frame.attackX, frame.attackY, &InputButtonHistoryState::release);

	// 上方向の入力をジャンプ状態に変換し、ガードは専用アクションから取得する。
	frame.jump = BuildJumpDirectionState(frame.direction, previousDirection);
	frame.guard = CopyButtonState(inputState.actions[static_cast<size_t>(Input::InputActionId::Guard)]);

	// 表示に使う方向と保持中の攻撃ボタンが前回と同じか記録する。
	frame.sameAsPrevious = previousFrame
		&& frame.direction == previousFrame->direction
		&& frame.attackPressMask == previousFrame->attackPressMask;

	return frame;
}

void InputHistorySystem::UpdateDisplayHistory(InputHistoryComponent& inputHistory, const InputHistoryFrame& frame)
{
	// 最新項目と同じ入力なら、項目を増やさず連続フレーム数だけを延ばす。
	if (inputHistory.displayEntryCount > 0
		&& IsSameDisplayInput(inputHistory.displayEntries[0], frame))
	{
		inputHistory.displayEntries[0].holdFrames = std::min(
			inputHistory.displayEntries[0].holdFrames + 1,
			InputHistoryComponent::MaxDisplayHoldFrames);
		return;
	}

	// 入力が変わったら古い項目を後ろへ送り、先頭に1フレームの新規項目を置く。
	const int newEntryCount = std::min(
		inputHistory.displayEntryCount + 1,
		InputHistoryComponent::DisplayHistoryEntryCount);
	for (int index = newEntryCount - 1; index > 0; --index)
	{
		inputHistory.displayEntries[static_cast<size_t>(index)] =
			inputHistory.displayEntries[static_cast<size_t>(index - 1)];
	}

	InputDisplayHistoryEntry entry;
	entry.direction = frame.direction;
	entry.attackPressMask = frame.attackPressMask;
	entry.holdFrames = 1;
	inputHistory.displayEntries[0] = entry;
	inputHistory.displayEntryCount = newEntryCount;
}

bool InputHistorySystem::IsSameDisplayInput(const InputDisplayHistoryEntry& entry, const InputHistoryFrame& frame)
{
	return entry.direction == frame.direction
		&& entry.attackPressMask == frame.attackPressMask;
}

int InputHistorySystem::ConvertMoveAxisToDirection(const Vector2& moveAxis)
{
	constexpr float DirectionThreshold = 0.5f;
	constexpr float Pi = 3.1415926535f;

	// 入力の大きさがしきい値未満ならテンキー中央の5として記録する。
	if (moveAxis.LengthSquared() < DirectionThreshold * DirectionThreshold)
	{
		return 5;
	}

	// アナログスティックでも方向が急に暴れないよう、倒した角度を 8 方向へ丸める。
	// キーボードや十字キーの Axis も同じルールを通るので、入力元が違っても履歴の形式は同一になる。
	float angleDegrees = std::atan2(moveAxis.y, moveAxis.x) * 180.0f / Pi;
	if (angleDegrees < 0.0f)
	{
		angleDegrees += 360.0f;
	}

	if (angleDegrees < 22.5f || angleDegrees >= 337.5f) return 6;
	if (angleDegrees < 67.5f) return 9;
	if (angleDegrees < 112.5f) return 8;
	if (angleDegrees < 157.5f) return 7;
	if (angleDegrees < 202.5f) return 4;
	if (angleDegrees < 247.5f) return 1;
	if (angleDegrees < 292.5f) return 2;
	return 3;
}

InputButtonHistoryState InputHistorySystem::BuildJumpDirectionState(int currentDirection, int previousDirection)
{
	// 上方向への進入を押下、上方向からの離脱を解放として記録する。
	const bool currentJump = IsJumpDirection(currentDirection);
	const bool previousJump = IsJumpDirection(previousDirection);

	InputButtonHistoryState button;
	button.trigger = !previousJump && currentJump;
	button.press = currentJump;
	button.release = previousJump && !currentJump;
	return button;
}

bool InputHistorySystem::IsJumpDirection(int direction)
{
	return direction == 7 || direction == 8 || direction == 9;
}

InputButtonHistoryState InputHistorySystem::CopyButtonState(const Input::InputActionState& actionState)
{
	InputButtonHistoryState button;
	button.trigger = actionState.trigger;
	button.press = actionState.press;
	button.release = actionState.release;
	return button;
}

uint32_t InputHistorySystem::BuildAttackMask(
	const InputButtonHistoryState& attackA,
	const InputButtonHistoryState& attackB,
	const InputButtonHistoryState& attackX,
	const InputButtonHistoryState& attackY,
	bool InputButtonHistoryState::* stateMember)
{
	uint32_t mask = 0;
	if (attackA.*stateMember)
	{
		mask |= InputHistoryAttackMask::AttackA;
	}
	if (attackB.*stateMember)
	{
		mask |= InputHistoryAttackMask::AttackB;
	}
	if (attackX.*stateMember)
	{
		mask |= InputHistoryAttackMask::AttackX;
	}
	if (attackY.*stateMember)
	{
		mask |= InputHistoryAttackMask::AttackY;
	}

	return mask;
}
