#pragma once

#include "Component/InputHistoryComponent.h"
#include "Core/GameObject.h"
#include "Data/AttackData.h"

#include <span>
#include <string>

class World;
struct CharacterAttackDataComponent;
struct CommandBufferComponent;
struct StateComponent;

enum class CommandDirectionMatchMode
{
	Exact,
	ContainsComponents,
};

struct CommandDirectionStep
{
	// 右向き基準のテンキー方向。
	int direction = 5;
	// 方向の完全一致を求めるか、上下左右の必要成分だけを照合するか。
	CommandDirectionMatchMode matchMode = CommandDirectionMatchMode::ContainsComponents;
};

class CommandInputSystem
{
public:
	/// <summary>対戦参加者の入力履歴から攻撃候補を登録する。</summary>
	/// <param name="world">入力履歴と先行入力バッファを持つ対戦World。</param>
	static void Update(World& world);
	/// <summary>入力判定と画面表示で共通のコマンド方向列を取得する。</summary>
	/// <param name="commandId">必殺技コマンド。</param>
	/// <returns>右向き基準の入力順。回転入力など方向列を持たない場合は空。</returns>
	static std::span<const CommandDirectionStep> GetDirectionalCommand(AttackCommandId commandId);

	// 成立フレームから先行入力の有効期限までの共通フレーム数。
	static constexpr int CommandBufferFrames = 5;

private:
	/// <summary>
	/// 1体の Player について、古いコマンド候補を消し、今フレーム成立したコマンドを追加する。
	/// </summary>
	/// <param name="world">対象 Component を取得する World。</param>
	/// <param name="objectId">コマンド候補を更新する Player GameObject ID。</param>
	static void UpdatePlayerCommandBuffer(World& world, GameObjectId objectId);
	/// <summary>
	/// 有効期限を過ぎた先行入力候補を無効化する。
	/// </summary>
	/// <param name="commandBuffer">更新する CommandBufferComponent。</param>
	/// <param name="currentFrameNumber">今フレームの入力履歴番号。</param>
	static void RemoveExpiredCommands(CommandBufferComponent& commandBuffer, int currentFrameNumber);
	/// <summary>
	/// ヒットストップ中に先行入力の有効期限だけを 1 フレーム延長する。
	/// </summary>
	/// <param name="commandBuffer">更新する CommandBufferComponent。</param>
	static void ExtendBufferedCommandExpiry(CommandBufferComponent& commandBuffer);
	/// <summary>
	/// 今フレームの攻撃 Trigger を起点に、キャラクターに割り当てられた通常攻撃と必殺技候補を登録する。
	/// </summary>
	/// <param name="commandBuffer">成立したコマンドを書き込む Component。</param>
	/// <param name="inputHistory">過去 30F 分の入力履歴。</param>
	/// <param name="characterAttackData">キャラクターに割り当てられた技一覧。</param>
	/// <param name="state">地上/空中の発動条件を確認する StateComponent。</param>
	static void RegisterCommandsFromLatestInput(
		CommandBufferComponent& commandBuffer,
		const InputHistoryComponent& inputHistory,
		const CharacterAttackDataComponent& characterAttackData,
		const StateComponent& state);
	/// <summary>
	/// コマンド候補をバッファへ追加し、満杯の場合は古い候補か低優先度候補を置き換える。
	/// </summary>
	/// <param name="commandBuffer">追加先の CommandBufferComponent。</param>
	/// <param name="attackSlotId">実行する攻撃スロット ID。</param>
	/// <param name="commandAcceptedFrame">コマンドが成立したフレーム番号。</param>
	/// <param name="priority">同一フレーム候補の優先度。</param>
	/// <param name="usableState">候補技が実行可能な状態。</param>
	static void AddBufferedCommand(
		CommandBufferComponent& commandBuffer,
		const std::string& attackSlotId,
		int commandAcceptedFrame,
		int priority,
		AttackUsableState usableState);
	/// <summary>
	/// 指定されたプリセットコマンドが入力履歴上で成立しているか確認する。
	/// </summary>
	/// <param name="inputHistory">検索対象の入力履歴。</param>
	/// <param name="commandId">確認するコマンド種別。</param>
	/// <returns>コマンドが成立していれば true。</returns>
	static bool MatchCommand(const InputHistoryComponent& inputHistory, AttackCommandId commandId);
	/// <summary>
	/// 上下左右成分がすべて入力履歴内に存在するか確認する。
	/// </summary>
	/// <param name="inputHistory">検索対象の入力履歴。</param>
	/// <returns>上下左右の全成分があり、4回以上の方向変化があれば true。</returns>
	static bool MatchFullRotateCommand(const InputHistoryComponent& inputHistory);
	/// <summary>
	/// 入力履歴を新しい順に遡り、指定した可変長の相対方向コマンドが成立しているか判定する。
	/// </summary>
	/// <param name="inputHistory">過去入力を持つ InputHistoryComponent。</param>
	/// <param name="relativeCommand">右向き基準の方向コマンド。例: 236 / 41236 / 236236。</param>
	/// <returns>コマンドが成立していれば true。</returns>
	static bool MatchDirectionCommand(
		const InputHistoryComponent& inputHistory,
		std::span<const CommandDirectionStep> relativeCommand);
	/// <summary>
	/// 最新履歴から指定フレーム分だけ古い InputHistoryFrame を取得する。
	/// </summary>
	/// <param name="inputHistory">ring buffer として保存された入力履歴。</param>
	/// <param name="offsetFromLatest">0 が最新、1 が 1 フレーム前。</param>
	/// <returns>存在する履歴へのポインタ。範囲外なら nullptr。</returns>
	static const InputHistoryFrame* GetHistoryFrameFromLatest(const InputHistoryComponent& inputHistory, int offsetFromLatest);
	/// <summary>
	/// 絶対方向入力を、入力フレーム時点の向きを基準にした相対方向へ変換する。
	/// </summary>
	/// <param name="direction">保存されているテンキー方向。</param>
	/// <param name="facingDirection">その入力フレーム時点のプレイヤー向き。</param>
	/// <returns>右向き基準へそろえたテンキー方向。</returns>
	static int ConvertToRelativeDirection(int direction, FacingDirection facingDirection);
	/// <summary>
	/// 入力方向が、コマンドステップの条件を満たしているか確認する。
	/// </summary>
	/// <param name="relativeDirection">右向き基準へ変換済みの入力方向。</param>
	/// <param name="step">判定するコマンドステップ。</param>
	/// <returns>条件を満たしていれば true。</returns>
	static bool DoesDirectionMatchStep(int relativeDirection, const CommandDirectionStep& step);
	/// <summary>
	/// テンキー方向を、上下左右の成分 mask に変換する。
	/// </summary>
	/// <param name="direction">右向き基準のテンキー方向。</param>
	/// <returns>方向が持つ上下左右成分の bit mask。</returns>
	static int GetDirectionComponentMask(int direction);
	/// <summary>
	/// AttackButtonId を InputHistoryFrame の攻撃ボタン mask に変換する。
	/// </summary>
	/// <param name="button">変換する攻撃ボタン ID。</param>
	/// <returns>対応する bit mask。未対応なら 0。</returns>
	static uint32_t GetAttackButtonMask(AttackButtonId button);
	/// <summary>
	/// 通常攻撃ボタンの優先度を返す。
	/// </summary>
	/// <param name="button">優先度を取得する攻撃ボタン。</param>
	/// <returns>A が最も高い通常攻撃優先度。</returns>
	static int GetNormalAttackPriority(AttackButtonId button);
	/// <summary>
	/// コマンド種別ごとの優先度を返す。
	/// </summary>
	/// <param name="commandId">優先度を取得するコマンド ID。</param>
	/// <returns>一回転、ヨガ、昇竜、波動・竜巻の順に高い優先度。</returns>
	static int GetCommandPriority(AttackCommandId commandId);
	/// <summary>
	/// 技の発動可能状態と現在の地上/空中状態が一致するか確認する。
	/// </summary>
	/// <param name="usableState">AttackData が要求する発動可能状態。</param>
	/// <param name="state">現在の Player 状態。</param>
	/// <returns>発動条件を満たしていれば true。</returns>
	static bool IsAttackUsableInState(AttackUsableState usableState, const StateComponent& state);
};
