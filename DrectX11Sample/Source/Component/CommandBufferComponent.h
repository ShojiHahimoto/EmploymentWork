#pragma once

#include "Component/Component.h"
#include "Data/AttackData.h"

#include <array>
#include <string>

/// <summary>
/// 入力履歴から成立した攻撃候補を、行動可能になるまで一時的に保持する。
/// </summary>
struct BufferedCommandInput
{
	// 実行候補の技スロットID。空文字は未使用枠。
	std::string attackSlotId;

	// コマンド成立時のフレーム番号。候補の新旧を比較する基準。
	int commandAcceptedFrame = 0;

	// 先行入力として受け付ける最後のフレーム番号。
	int bufferExpireFrame = 0;

	// 同時に成立した候補の優先度。必殺技を通常攻撃より優先する。
	int priority = 0;

	// 候補の実行時に照合する地上・空中の条件。
	AttackUsableState usableState = AttackUsableState::Ground;

	// この枠に有効な攻撃候補が入っている場合はtrue。
	bool valid = false;
};

struct CommandBufferComponent : public Component
{
	// 優先度比較のために同時に保持できる候補数。
	static constexpr int MaxBufferedCommands = 8;

	// 先行入力として保持している攻撃候補の格納枠。
	std::array<BufferedCommandInput, MaxBufferedCommands> commands = {};
};
