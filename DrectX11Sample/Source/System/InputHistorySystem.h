#pragma once

#include "Component/InputHistoryComponent.h"
#include "Core/GameObject.h"
#include "Input/InputTypes.h"

class World;

class InputHistorySystem
{
public:
	/// <summary>対戦プレイヤーの確定済み入力を履歴に保存する。</summary>
	/// <param name="world">対戦参加者と入力履歴を保持するWorld。</param>
	static void Update(World& world);

private:
	/// <summary>
	/// 指定された Player GameObject の InputHistoryComponent に、1 フレーム分の入力履歴を書き込む。
	/// </summary>
	/// <param name="world">対象 Component を取得するための World。</param>
	/// <param name="objectId">入力履歴を更新する GameObject の ID。</param>
	/// <param name="playerIndex">InputSystem から読む PlayerInputState の番号。</param>
	static void UpdateInputHistory(World& world, GameObjectId objectId, int playerIndex);
	/// <summary>
	/// InputSystem の PlayerInputState を、格闘ゲーム用の InputHistoryFrame に変換する。
	/// </summary>
	/// <param name="inputState">InputSystem が今フレーム確定した 1 Player 分の入力状態。</param>
	/// <param name="facingDirection">この入力が発生した時点のプレイヤー向き。</param>
	/// <param name="frameNumber">履歴に保存する通しフレーム番号。</param>
	/// <param name="previousFrame">前回保存した入力履歴。存在しない場合は nullptr。</param>
	/// <returns>テンキー方向、攻撃、ジャンプ、ガードをまとめた今フレームの入力履歴。</returns>
	static InputHistoryFrame BuildHistoryFrame(
		const Input::PlayerInputState& inputState,
		FacingDirection facingDirection,
		int frameNumber,
		const InputHistoryFrame* previousFrame);
	/// <summary>
	/// 入力表示用の圧縮履歴を、今フレームの入力内容で更新する。
	/// </summary>
	/// <param name="inputHistory">表示用履歴を保持する InputHistoryComponent。</param>
	/// <param name="frame">今フレームの入力履歴。</param>
	static void UpdateDisplayHistory(InputHistoryComponent& inputHistory, const InputHistoryFrame& frame);
	/// <summary>
	/// 表示履歴の先頭項目と今フレーム入力が、画面表示上同じ内容か確認する。
	/// </summary>
	/// <param name="entry">比較する表示履歴項目。</param>
	/// <param name="frame">今フレームの入力履歴。</param>
	/// <returns>方向と攻撃 Press の組み合わせが一致していれば true。</returns>
	static bool IsSameDisplayInput(const InputDisplayHistoryEntry& entry, const InputHistoryFrame& frame);
	/// <summary>移動軸をテンキー表記の方向に変換する。</summary>
	/// <param name="moveAxis">左右・上下の移動入力。</param>
	/// <returns>入力方向に対応する1〜9の値。中立は5。</returns>
	static int ConvertMoveAxisToDirection(const DirectX::SimpleMath::Vector2& moveAxis);
	/// <summary>
	/// 現在方向と前フレーム方向から、ジャンプ入力の Trigger / Press / Release を作る。
	/// </summary>
	/// <param name="currentDirection">今フレームのテンキー方向。</param>
	/// <param name="previousDirection">前フレームのテンキー方向。</param>
	/// <returns>7 / 8 / 9 方向をジャンプ入力として扱ったボタン相当の入力状態。</returns>
	static InputButtonHistoryState BuildJumpDirectionState(int currentDirection, int previousDirection);
	/// <summary>
	/// テンキー方向がジャンプ方向かどうかを判定する。
	/// </summary>
	/// <param name="direction">判定するテンキー方向。</param>
	/// <returns>7 / 8 / 9 のいずれかなら true、それ以外なら false。</returns>
	static bool IsJumpDirection(int direction);
	/// <summary>
	/// InputSystem が判定済みの Button Action 状態を、入力履歴用の状態へコピーする。
	/// </summary>
	/// <param name="actionState">InputSystem 側の Trigger / Press / Release を持つ Action 状態。</param>
	/// <returns>InputHistoryComponent に保存するためのボタン入力状態。</returns>
	static InputButtonHistoryState CopyButtonState(const Input::InputActionState& actionState);
	/// <summary>
	/// 4 種の攻撃ボタン状態から、指定された状態だけをまとめたビットマスクを作る。
	/// </summary>
	/// <param name="attackA">AttackA の入力状態。</param>
	/// <param name="attackB">AttackB の入力状態。</param>
	/// <param name="attackX">AttackX の入力状態。</param>
	/// <param name="attackY">AttackY の入力状態。</param>
	/// <param name="stateMember">trigger / press / release のどれを mask 化するか。</param>
	/// <returns>入力中の攻撃ボタンを表すビットマスク。</returns>
	static uint32_t BuildAttackMask(
		const InputButtonHistoryState& attackA,
		const InputButtonHistoryState& attackB,
		const InputButtonHistoryState& attackX,
		const InputButtonHistoryState& attackY,
		bool InputButtonHistoryState::* stateMember);
};
