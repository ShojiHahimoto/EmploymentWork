#include "System/CommandInputSystem.h"

#include "Component/CharacterAttackDataComponent.h"
#include "Component/CommandBufferComponent.h"
#include "Component/StateComponent.h"
#include "Core/World.h"

namespace
{
	constexpr int NormalAttackYPriority = 101;
	constexpr int NormalAttackXPriority = 102;
	constexpr int NormalAttackBPriority = 103;
	constexpr int NormalAttackAPriority = 104;
	constexpr int HadoukenPriority = 200;
	constexpr int TatsumakiPriority = 200;
	constexpr int ShoryuuPriority = 300;
	constexpr int YogaPriority = 400;
	constexpr int FullRotatePriority = 500;

	constexpr int DirectionUp = 1 << 0;
	constexpr int DirectionDown = 1 << 1;
	constexpr int DirectionBack = 1 << 2;
	constexpr int DirectionForward = 1 << 3;
	constexpr int FullRotateRequiredDirectionCount = 4;

	constexpr CommandDirectionStep HadoukenCommand[] =
	{
		{ 2, CommandDirectionMatchMode::ContainsComponents },
		{ 3, CommandDirectionMatchMode::ContainsComponents },
		{ 6, CommandDirectionMatchMode::ContainsComponents },
	};

	constexpr CommandDirectionStep TatumakiCommand[] =
	{
		{ 2, CommandDirectionMatchMode::ContainsComponents },
		{ 1, CommandDirectionMatchMode::ContainsComponents },
		{ 4, CommandDirectionMatchMode::ContainsComponents },
	};

	constexpr CommandDirectionStep ShoryuuCommand[] =
	{
		{ 6, CommandDirectionMatchMode::ContainsComponents },
		{ 2, CommandDirectionMatchMode::ContainsComponents },
		{ 6, CommandDirectionMatchMode::ContainsComponents },
	};

	constexpr CommandDirectionStep YogaCommand[] =
	{
		{ 4, CommandDirectionMatchMode::ContainsComponents },
		{ 1, CommandDirectionMatchMode::ContainsComponents },
		{ 2, CommandDirectionMatchMode::ContainsComponents },
		{ 3, CommandDirectionMatchMode::ContainsComponents },
		{ 6, CommandDirectionMatchMode::ContainsComponents },
	};

	constexpr CommandDirectionStep ReverseYogaCommand[] =
	{
		{ 6, CommandDirectionMatchMode::ContainsComponents },
		{ 3, CommandDirectionMatchMode::ContainsComponents },
		{ 2, CommandDirectionMatchMode::ContainsComponents },
		{ 1, CommandDirectionMatchMode::ContainsComponents },
		{ 4, CommandDirectionMatchMode::ContainsComponents },
	};

	/// <summary>
	/// 指定 mask に任意の入力が含まれているか確認する。
	/// </summary>
	/// <param name="mask">判定対象の入力 mask。</param>
	/// <param name="buttonMask">確認するボタン mask。</param>
	/// <returns>buttonMask が含まれていれば true。</returns>
	bool HasButton(uint32_t mask, uint32_t buttonMask)
	{
		return (mask & buttonMask) != 0;
	}
}

void CommandInputSystem::Update(World& world)
{
	// 対戦枠に登録されたプレイヤーの先行入力を更新する。
	for (int playerIndex = 0; playerIndex < World::BattlePlayerCount; ++playerIndex)
	{
		const GameObjectId objectId = world.GetBattlePlayerId(playerIndex);
		if (objectId == INVALID_GAME_OBJECT_ID)
		{
			continue;
		}

		UpdatePlayerCommandBuffer(world, objectId);
	}
}

void CommandInputSystem::UpdatePlayerCommandBuffer(World& world, GameObjectId objectId)
{
	// 判定元の入力履歴と技割り当て、候補の書き込み先を取得する。
	CommandBufferComponent* commandBuffer = world.GetComponent<CommandBufferComponent>(objectId);
	const InputHistoryComponent* inputHistory = world.GetComponent<InputHistoryComponent>(objectId);
	const CharacterAttackDataComponent* characterAttackData = world.GetComponent<CharacterAttackDataComponent>(objectId);
	const StateComponent* state = world.GetComponent<StateComponent>(objectId);
	if (!commandBuffer
		|| !inputHistory
		|| !characterAttackData
		|| !state
		|| inputHistory->latestFrameIndex < 0)
	{
		return;
	}

	// 投げ拘束中は以前の攻撃候補も消し、解放後に持ち越さない。
	const InputHistoryFrame& latestFrame = inputHistory->frames[inputHistory->latestFrameIndex];
	if (state->currentActionState == PlayerActionState::ThrowLocked)
	{
		commandBuffer->commands = {};
		return;
	}

	// 通常進行時だけ、期限を過ぎた候補を先に除く。
	if (!world.IsHitStopActive())
	{
		RemoveExpiredCommands(*commandBuffer, latestFrame.frameNumber);
	}

	// 今回の入力を登録し、ヒットストップ中は新旧すべての有効候補の期限を延長する。
	RegisterCommandsFromLatestInput(*commandBuffer, *inputHistory, *characterAttackData, *state);
	if (world.IsHitStopActive())
	{
		ExtendBufferedCommandExpiry(*commandBuffer);
	}
}

void CommandInputSystem::RemoveExpiredCommands(CommandBufferComponent& commandBuffer, int currentFrameNumber)
{
	for (BufferedCommandInput& command : commandBuffer.commands)
	{
		if (command.valid && command.bufferExpireFrame < currentFrameNumber)
		{
			command = BufferedCommandInput{};
		}
	}
}

void CommandInputSystem::ExtendBufferedCommandExpiry(CommandBufferComponent& commandBuffer)
{
	for (BufferedCommandInput& command : commandBuffer.commands)
	{
		if (command.valid)
		{
			++command.bufferExpireFrame;
		}
	}
}

void CommandInputSystem::RegisterCommandsFromLatestInput(
	CommandBufferComponent& commandBuffer,
	const InputHistoryComponent& inputHistory,
	const CharacterAttackDataComponent& characterAttackData,
	const StateComponent& state)
{
	// 攻撃ボタンの押下開始を起点に、押されたボタンへ割り当てた技を探す。
	const InputHistoryFrame* latestFrame = GetHistoryFrameFromLatest(inputHistory, 0);
	if (!latestFrame || latestFrame->attackTriggerMask == 0)
	{
		return;
	}

	const int commandAcceptedFrame = latestFrame->frameNumber;
	for (const CharacterAssignedAttackData& assignedAttack : characterAttackData.attacks)
	{
		const uint32_t buttonMask = GetAttackButtonMask(assignedAttack.button);
		if (buttonMask == 0 || !HasButton(latestFrame->attackTriggerMask, buttonMask))
		{
			continue;
		}

		// 通常技の枠では、技の分類と地上・空中条件を照合して登録する。
		if (assignedAttack.slotType == AttackSlotType::Normal)
		{
			if (assignedAttack.attack.attackKind != AttackKind::Normal
				|| !IsAttackUsableInState(assignedAttack.attack.usableState, state))
			{
				continue;
			}

			AddBufferedCommand(
				commandBuffer,
				assignedAttack.slotId,
				commandAcceptedFrame,
				GetNormalAttackPriority(assignedAttack.button),
				assignedAttack.attack.usableState);
			continue;
		}

		// 必殺技の枠では、発動条件に加えて方向コマンドの成立も確認する。
		if (assignedAttack.slotType != AttackSlotType::Special
			|| assignedAttack.attack.attackKind != AttackKind::Special
			|| !IsAttackUsableInState(assignedAttack.attack.usableState, state)
			|| !MatchCommand(inputHistory, assignedAttack.attack.commandId))
		{
			continue;
		}

		AddBufferedCommand(
			commandBuffer,
			assignedAttack.slotId,
			commandAcceptedFrame,
			GetCommandPriority(assignedAttack.attack.commandId),
			assignedAttack.attack.usableState);
	}
}

void CommandInputSystem::AddBufferedCommand(
	CommandBufferComponent& commandBuffer,
	const std::string& attackSlotId,
	int commandAcceptedFrame,
	int priority,
	AttackUsableState usableState)
{
	// 未使用の枠があれば、成立フレームと有効期限を設定して登録する。
	for (BufferedCommandInput& command : commandBuffer.commands)
	{
		if (!command.valid)
		{
			command.attackSlotId = attackSlotId;
			command.commandAcceptedFrame = commandAcceptedFrame;
			command.bufferExpireFrame = commandAcceptedFrame + CommandBufferFrames;
			command.priority = priority;
			command.usableState = usableState;
			command.valid = true;
			return;
		}
	}

	// 満杯なら最も古い候補を差し替える。同時成立では優先度が低い候補を先に外す。
	int replaceIndex = 0;
	for (int index = 1; index < CommandBufferComponent::MaxBufferedCommands; ++index)
	{
		const BufferedCommandInput& current = commandBuffer.commands[index];
		const BufferedCommandInput& replace = commandBuffer.commands[replaceIndex];
		if (current.commandAcceptedFrame < replace.commandAcceptedFrame
			|| (current.commandAcceptedFrame == replace.commandAcceptedFrame && current.priority < replace.priority))
		{
			replaceIndex = index;
		}
	}

	BufferedCommandInput& command = commandBuffer.commands[replaceIndex];
	command.attackSlotId = attackSlotId;
	command.commandAcceptedFrame = commandAcceptedFrame;
	command.bufferExpireFrame = commandAcceptedFrame + CommandBufferFrames;
	command.priority = priority;
	command.usableState = usableState;
	command.valid = true;
}

bool CommandInputSystem::MatchCommand(const InputHistoryComponent& inputHistory, AttackCommandId commandId)
{
	if (commandId == AttackCommandId::FullRotate)
	{
		return MatchFullRotateCommand(inputHistory);
	}

	const auto steps = GetDirectionalCommand(commandId);

	return !steps.empty() && MatchDirectionCommand(inputHistory, steps);
}

std::span<const CommandDirectionStep> CommandInputSystem::GetDirectionalCommand(AttackCommandId commandId)
{
	switch (commandId)
	{
	case AttackCommandId::Hadouken:
		return HadoukenCommand;
	case AttackCommandId::Tatsumaki:
		return TatumakiCommand;
	case AttackCommandId::Shoryuu:
		return ShoryuuCommand;
	case AttackCommandId::Yoga:
		return YogaCommand;
	case AttackCommandId::ReverseYoga:
		return ReverseYogaCommand;
	default:
		return {};
	}
}

bool CommandInputSystem::MatchFullRotateCommand(const InputHistoryComponent& inputHistory)
{
	// 中立と連続する同方向を除き、履歴に含まれる方向成分と入力回数を集計する。
	int componentMask = 0;
	int acceptedDirectionCount = 0;
	int lastAcceptedDirection = 0;

	for (int offset = 0; offset < inputHistory.storedFrameCount; ++offset)
	{
		const InputHistoryFrame* frame = GetHistoryFrameFromLatest(inputHistory, offset);
		if (!frame)
		{
			continue;
		}

		const int relativeDirection = ConvertToRelativeDirection(frame->direction, frame->facingDirection);
		if (relativeDirection == 5 || relativeDirection == lastAcceptedDirection)
		{
			continue;
		}

		lastAcceptedDirection = relativeDirection;
		++acceptedDirectionCount;
		componentMask |= GetDirectionComponentMask(relativeDirection);
	}

	// 上下前後のすべての成分と、規定回数以上の方向入力を要求する。
	constexpr int RequiredMask = DirectionUp | DirectionDown | DirectionBack | DirectionForward;
	return acceptedDirectionCount >= FullRotateRequiredDirectionCount
		&& (componentMask & RequiredMask) == RequiredMask;
}

bool CommandInputSystem::MatchDirectionCommand(
	const InputHistoryComponent& inputHistory,
	std::span<const CommandDirectionStep> relativeCommand)
{
	if (relativeCommand.empty())
	{
		return false;
	}

	// 新しい入力からさかのぼり、方向列の末尾から先頭へ順に照合する。
	int targetIndex = static_cast<int>(relativeCommand.size()) - 1;
	int lastAcceptedDirection = 0;

	for (int offset = 0; offset < inputHistory.storedFrameCount && targetIndex >= 0; ++offset)
	{
		const InputHistoryFrame* frame = GetHistoryFrameFromLatest(inputHistory, offset);
		if (!frame)
		{
			continue;
		}

		const int relativeDirection = ConvertToRelativeDirection(frame->direction, frame->facingDirection);
		if (relativeDirection == 5)
		{
			continue;
		}

		// 同じ方向を押し続けたフレームは 1 回分として扱う。
		// これにより、斜め 1 回だけで 236 などの複数ステップが成立しないようにする。
		if (relativeDirection == lastAcceptedDirection)
		{
			continue;
		}

		if (DoesDirectionMatchStep(relativeDirection, relativeCommand[static_cast<size_t>(targetIndex)]))
		{
			lastAcceptedDirection = relativeDirection;
			--targetIndex;
		}
	}

	return targetIndex < 0;
}

const InputHistoryFrame* CommandInputSystem::GetHistoryFrameFromLatest(
	const InputHistoryComponent& inputHistory,
	int offsetFromLatest)
{
	if (inputHistory.latestFrameIndex < 0
		|| offsetFromLatest < 0
		|| offsetFromLatest >= inputHistory.storedFrameCount)
	{
		return nullptr;
	}

	// 最新位置から指定分だけ戻し、先頭を越えたらリングの末尾側へ回す。
	int frameIndex = inputHistory.latestFrameIndex - offsetFromLatest;
	while (frameIndex < 0)
	{
		frameIndex += InputHistoryComponent::HistoryFrameCount;
	}

	return &inputHistory.frames[frameIndex];
}

int CommandInputSystem::ConvertToRelativeDirection(int direction, FacingDirection facingDirection)
{
	if (facingDirection == FacingDirection::Right)
	{
		return direction;
	}

	// 左向きの履歴は左右成分だけを反転し、右向き基準の方向列と比較できるようにする。
	switch (direction)
	{
	case 1: return 3;
	case 3: return 1;
	case 4: return 6;
	case 6: return 4;
	case 7: return 9;
	case 9: return 7;
	default:
		return direction;
	}
}

bool CommandInputSystem::DoesDirectionMatchStep(int relativeDirection, const CommandDirectionStep& step)
{
	if (step.matchMode == CommandDirectionMatchMode::Exact)
	{
		return relativeDirection == step.direction;
	}

	const int inputMask = GetDirectionComponentMask(relativeDirection);
	const int requiredMask = GetDirectionComponentMask(step.direction);
	return requiredMask != 0
		&& (inputMask & requiredMask) == requiredMask;
}

int CommandInputSystem::GetDirectionComponentMask(int direction)
{
	switch (direction)
	{
	case 1: return DirectionDown | DirectionBack;
	case 2: return DirectionDown;
	case 3: return DirectionDown | DirectionForward;
	case 4: return DirectionBack;
	case 6: return DirectionForward;
	case 7: return DirectionUp | DirectionBack;
	case 8: return DirectionUp;
	case 9: return DirectionUp | DirectionForward;
	default:
		return 0;
	}
}

uint32_t CommandInputSystem::GetAttackButtonMask(AttackButtonId button)
{
	switch (button)
	{
	case AttackButtonId::AttackA:
		return InputHistoryAttackMask::AttackA;
	case AttackButtonId::AttackB:
		return InputHistoryAttackMask::AttackB;
	case AttackButtonId::AttackX:
		return InputHistoryAttackMask::AttackX;
	case AttackButtonId::AttackY:
		return InputHistoryAttackMask::AttackY;
	default:
		return 0;
	}
}

int CommandInputSystem::GetNormalAttackPriority(AttackButtonId button)
{
	switch (button)
	{
	case AttackButtonId::AttackA:
		return NormalAttackAPriority;
	case AttackButtonId::AttackB:
		return NormalAttackBPriority;
	case AttackButtonId::AttackX:
		return NormalAttackXPriority;
	case AttackButtonId::AttackY:
		return NormalAttackYPriority;
	default:
		return 0;
	}
}

int CommandInputSystem::GetCommandPriority(AttackCommandId commandId)
{
	switch (commandId)
	{
	case AttackCommandId::FullRotate:
		return FullRotatePriority;
	case AttackCommandId::Yoga:
	case AttackCommandId::ReverseYoga:
		return YogaPriority;
	case AttackCommandId::Shoryuu:
		return ShoryuuPriority;
	case AttackCommandId::Hadouken:
		return HadoukenPriority;
	case AttackCommandId::Tatsumaki:
		return TatsumakiPriority;
	default:
		return 0;
	}
}

bool CommandInputSystem::IsAttackUsableInState(AttackUsableState usableState, const StateComponent& state)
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
