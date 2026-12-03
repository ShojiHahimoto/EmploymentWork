#pragma once

#include "Component/InputHistoryComponent.h"
#include "Component/StateComponent.h"
#include "Core/GameObject.h"
#include "Data/AttackData.h"

#include <string>

class World;
struct CharacterAttackDataComponent;
struct CommandBufferComponent;
struct HitBoxComponent;
struct VelocityComponent;

struct PlayerActionDecision
{
	PlayerActionState nextActionState = PlayerActionState::Idle;

	// Same PlayerActionState can be restarted by a new accepted input.
	// Example: a finished attack accepts another attack and actionFrame must return to 0.
	bool restartAction = false;

	// 攻撃へ遷移する場合に、CharacterAttackDataComponent のどの slotId を使うかを指定する。
	std::string attackSlotId;

	// CommandBufferComponent から選んだ候補を、攻撃開始時に消費するための識別情報。
	bool consumeCommand = false;
	int commandAcceptedFrame = -1;

	// Down へ遷移する場合だけ、どの入り方のダウンモーションを使うか指定する。
	DownMotionType downMotionType = DownMotionType::Default;
};

class StateUpdateSystem
{
public:
	// Updates PlayerActionState and actionFrame from input history and current player conditions.
	static void Update(World& world);
	static void UpdateAfterRoundEnd(World& world, int winner, bool knockOut);
	static bool IsFinishingAttack(PlayerActionState action);
	static int GetDownFrames(DownMotionType type);
	static void StartAction(World &world, GameObjectId objectId, const PlayerActionDecision &decision);

private:
	static void UpdatePlayerState(World& world, GameObjectId objectId, bool allowInput);
	static PlayerActionDecision DecideNextAction(
		const StateComponent& state,
		const VelocityComponent& velocity,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer,
		const HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData,
		bool allowInput);
	static PlayerActionDecision DecideAirAttackLanding(
		const StateComponent& state,
		const HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData);
	static PlayerActionDecision DecideAttackCancelAction(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer,
		const HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData);
	static PlayerActionDecision DecideBufferedAttack(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer);
	static PlayerActionDecision DecideBufferedCancelAttack(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer,
		const CharacterAttackDataComponent* attackData,
		const AttackCancelSettingData& cancelSetting);
	static PlayerActionDecision DecideJumpCancelAction(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const AttackCancelSettingData& cancelSetting);
	static PlayerActionDecision DecideJumpStartupAction(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer);
	static PlayerActionDecision DecideNeutralAction(
		const StateComponent& state,
		const VelocityComponent& velocity,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer);
	static bool HasCrouchDirection(int direction);
	static bool HasHorizontalMoveDirection(int direction);
	static bool IsJumpStartupAction(PlayerActionState actionState);
	static PlayerActionState ConvertJumpStartupToJump(PlayerActionState actionState);
	static bool TrySelectBufferedAttack(
		const CommandBufferComponent* commandBuffer,
		const StateComponent& state,
		int currentFrameNumber,
		std::string& outAttackSlotId,
		int& outCommandAcceptedFrame);
	static bool IsBufferedAttackUsableInCurrentState(AttackUsableState usableState, const StateComponent& state);
	static bool HasCurrentAttackReachedActiveFrame(
		const StateComponent& state,
		const HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData);
	static bool IsAttackActionState(PlayerActionState actionState);
	static bool IsAttackCancelWindowActive(const AttackData& attack, int actionFrame);
	static bool HasCancelType(const AttackCancelSettingData& cancelSetting, AttackCancelType cancelType);
	static AttackCancelType GetAttackCancelType(const CharacterAssignedAttackData& attack);
	static const CharacterAssignedAttackData* FindAssignedAttack(
		const CharacterAttackDataComponent* attackData,
		const std::string& attackSlotId);
	static bool IsLockedAction(PlayerActionState actionState);
	static bool IsActionFinished(const StateComponent& state);
	static int CalculateAttackTotalFrames(const CharacterAttackDataComponent* attackData, const std::string& attackSlotId);
	static CameraYFollowMode DecideCameraYFollowMode(
		PlayerActionState nextActionState,
		bool isGrounded,
		CameraYFollowMode previousMode);
	static void ApplyActionState(
		StateComponent& state,
		HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData,
		CommandBufferComponent* commandBuffer,
		const PlayerActionDecision& decision);
	static void ConsumeBufferedCommand(CommandBufferComponent* commandBuffer, const PlayerActionDecision& decision);
};
