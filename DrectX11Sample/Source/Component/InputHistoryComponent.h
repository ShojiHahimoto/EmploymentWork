#pragma once

#include "Component/Component.h"
#include "Component/StateComponent.h"

#include <array>
#include <cstdint>

namespace InputHistoryAttackMask
{
	constexpr uint32_t AttackA = 1u << 0;
	constexpr uint32_t AttackB = 1u << 1;
	constexpr uint32_t AttackX = 1u << 2;
	constexpr uint32_t AttackY = 1u << 3;
}

struct InputButtonHistoryState
{
	// このフレームで押し始めた場合はtrue。
	bool trigger = false;
	// このフレームで押されている場合はtrue。
	bool press = false;
	// このフレームで離した場合はtrue。
	bool release = false;
};

struct InputHistoryFrame
{
	// 先行入力の有効期限や表示時間の計算に使う履歴の通しフレーム番号。
	int frameNumber = 0;

	// テンキー表記の方向入力。中央の5を未入力として扱う。
	int direction = 5;

	// 方向入力を前後の相対方向へ変換する際に使う、記録時の向き。
	FacingDirection facingDirection = FacingDirection::Right;

	// 攻撃Aの押下・保持・解放状態。
	InputButtonHistoryState attackA;
	// 攻撃Bの押下・保持・解放状態。
	InputButtonHistoryState attackB;
	// 攻撃Xの押下・保持・解放状態。
	InputButtonHistoryState attackX;
	// 攻撃Yの押下・保持・解放状態。
	InputButtonHistoryState attackY;
	// 専用投げ入力の押下・保持・解放状態。
	InputButtonHistoryState throwButton;

	// このフレームで押し始めた攻撃ボタン群のビットマスク。
	uint32_t attackTriggerMask = 0;
	// このフレームで押されている攻撃ボタン群のビットマスク。
	uint32_t attackPressMask = 0;
	// このフレームで離した攻撃ボタン群のビットマスク。
	uint32_t attackReleaseMask = 0;

	// 方向入力が7・8・9かどうかから作るジャンプ入力の状態。
	InputButtonHistoryState jump;
	// ガード入力の押下・保持・解放状態。
	InputButtonHistoryState guard;

	// 方向と押している攻撃ボタン群が前フレームと同じならtrue。
	bool sameAsPrevious = false;
};

struct InputDisplayHistoryEntry
{
	// HUDに表示するテンキー方向。
	int direction = 5;

	// HUDに表示する、保持中の攻撃ボタン群。
	uint32_t attackPressMask = 0;

	// 同じ方向と攻撃ボタン群が連続したフレーム数。
	int holdFrames = 0;
};

struct InputHistoryComponent : public Component
{
	// コマンド検索用のリングバッファに保存するフレーム数。
	static constexpr int HistoryFrameCount = 15;

	// HUDに保持できる圧縮履歴の項目数。
	static constexpr int DisplayHistoryEntryCount = 15;
	// HUDで表示する連続フレーム数の上限。
	static constexpr int MaxDisplayHoldFrames = 99;

	// フレーム単位で記録した入力のリングバッファ。
	std::array<InputHistoryFrame, HistoryFrameCount> frames = {};
	// 最新記録の配列位置。未記録なら-1。
	int latestFrameIndex = -1;
	// リングバッファの有効な記録数。
	int storedFrameCount = 0;
	// 次に記録する入力へ付与する通しフレーム番号。
	int nextFrameNumber = 0;

	// 同じ入力の連続をまとめたHUD用履歴。最新項目は添字0。
	std::array<InputDisplayHistoryEntry, DisplayHistoryEntryCount> displayEntries = {};
	// HUD用履歴に入っている有効項目数。
	int displayEntryCount = 0;
};
