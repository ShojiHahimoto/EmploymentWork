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
	// このフレームの更新後に採用する行動。
	PlayerActionState nextActionState = PlayerActionState::Idle;

	// 同じ行動に遷移するときも、先頭フレームから開始する場合はtrue。
	bool restartAction = false;

	// 攻撃へ遷移する場合に、CharacterAttackDataComponent のどの slotId を使うかを指定する。
	std::string attackSlotId;

	// 技の開始と同時に先行入力候補を消費する場合はtrue。
	bool consumeCommand = false;
	// 選んだ候補を技スロットと合わせて識別する成立フレーム。未選択は-1。
	int commandAcceptedFrame = -1;

	// Down へ遷移する場合だけ、どの入り方のダウンモーションを使うか指定する。
	DownMotionType downMotionType = DownMotionType::Default;
};

class StateUpdateSystem
{
public:
	/// <summary>次の状態更新で振り向きをできない状態（攻撃中など）が解けるか判定する。</summary>
	/// <param name="world">現在の行動と技データを保持するWorld。</param>
	/// <param name="id">確認するプレイヤー。</param>
	/// <returns>このフレームの行動選択より前に振り向ける場合はtrue。</returns>
	static bool ReleasesFacingThisFrame(World& world, GameObjectId id);
	/// <summary>入力履歴と対戦状態から、プレイヤーの行動を更新する。</summary>
	/// <param name="world">対戦参加者の状態と入力履歴を保持するWorld。</param>
	static void Update(World& world);
	/// <summary>決着時点の行動を、新規入力と技キャンセルなしで進める。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="winner">勝者側。引き分けの場合は-1。</param>
	/// <param name="knockOut">HPによる決着の場合はtrue。</param>
	static void UpdateAfterRoundEnd(World& world, int winner, bool knockOut);
	/// <summary>決着後に終了を待つ技と着地硬直を判定する。</summary>
	/// <param name="action">現在の行動。</param>
	/// <returns>勝利演出で上書きせずに進める行動ならtrue。</returns>
	static bool IsFinishingAttack(PlayerActionState action);
	/// <summary>ダウンの種類に応じた起き上がりまでの時間を返す。</summary>
	/// <param name="type">ダウンへ入るときの種類。</param>
	/// <returns>ダウン状態を維持するフレーム数。</returns>
	static int GetDownFrames(DownMotionType type);
	/// <summary>外部で確定した行動を通常の状態遷移と同じ処理で開始する。</summary>
	/// <param name="world">対象プレイヤーが存在する World。</param>
	/// <param name="objectId">行動を開始するプレイヤー。</param>
	/// <param name="decision">開始する行動と技スロット。</param>
	static void StartAction(World &world, GameObjectId objectId, const PlayerActionDecision &decision);

private:
	/// <summary>
	/// 1体の Player について、入力履歴と現在状態から今フレームの PlayerActionState を確定する。
	/// </summary>
	/// <param name="world">対象 Component を取得する World。</param>
	/// <param name="objectId">状態を更新する Player GameObject の ID。</param>
	/// <param name="allowInput">今の入力と先行入力で行動を開始できる場合はtrue。</param>
	static void UpdatePlayerState(World& world, GameObjectId objectId, bool allowInput);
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
	static PlayerActionDecision DecideNextAction(
		const StateComponent& state,
		const VelocityComponent& velocity,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer,
		const HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData,
		bool allowInput);
	/// <summary>
	/// 空中攻撃中に接地した場合、発生前なら硬直なし、発生以降なら着地硬直へ遷移する。
	/// </summary>
	/// <param name="state">現在の AirAttack 状態と actionFrame。</param>
	/// <param name="hitBox">現在実行中の攻撃スロットを持つ HitBoxComponent。</param>
	/// <param name="attackData">発生フレームを確認する CharacterAttackDataComponent。</param>
	/// <returns>Idle または LandingRecovery への遷移 Decision。</returns>
	static PlayerActionDecision DecideAirAttackLanding(
		const StateComponent& state,
		const HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData);
	/// <summary>
	/// 現在攻撃中の技データと入力候補から、攻撃キャンセルで採用する行動を決める。
	/// </summary>
	/// <param name="state">現在の攻撃状態と actionFrame を持つ StateComponent。</param>
	/// <param name="inputFrame">今フレームの入力履歴。</param>
	/// <param name="commandBuffer">攻撃入力から作られた先行入力候補。</param>
	/// <param name="hitBox">現在実行中の攻撃スロットを持つ HitBoxComponent。</param>
	/// <param name="attackData">現在技と次候補技を検索する CharacterAttackDataComponent。</param>
	/// <returns>キャンセル成立時の Decision。成立しない場合は空 Decision。</returns>
	static PlayerActionDecision DecideAttackCancelAction(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer,
		const HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData);
	/// <summary>
	/// CommandBufferComponent から攻撃候補を選び、地上/空中の攻撃 ActionState へ変換する。
	/// </summary>
	/// <param name="state">接地状態を持つ StateComponent。</param>
	/// <param name="inputFrame">現在フレーム番号を持つ入力履歴。</param>
	/// <param name="commandBuffer">攻撃入力から作られた先行入力候補。</param>
	/// <returns>攻撃候補があれば攻撃 Decision。なければ Idle の空 Decision。</returns>
	static PlayerActionDecision DecideBufferedAttack(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer);
	/// <summary>
	/// キャンセル可能な攻撃候補だけを CommandBufferComponent から選ぶ。
	/// </summary>
	/// <param name="state">接地状態を持つ StateComponent。</param>
	/// <param name="inputFrame">現在フレーム番号を持つ入力履歴。</param>
	/// <param name="commandBuffer">攻撃入力から作られた先行入力候補。</param>
	/// <param name="attackData">候補 slotId から技種別を確認する CharacterAttackDataComponent。</param>
	/// <param name="cancelSetting">現在技が許可しているキャンセル設定。</param>
	/// <returns>キャンセル可能な攻撃候補があれば攻撃 Decision。なければ空 Decision。</returns>
	static PlayerActionDecision DecideBufferedCancelAttack(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer,
		const CharacterAttackDataComponent* attackData,
		const AttackCancelSettingData& cancelSetting);
	/// <summary>
	/// Jump Cancel が許可されている時に、方向入力からジャンプ移行状態を選ぶ。
	/// </summary>
	/// <param name="state">接地状態と向きを持つ StateComponent。</param>
	/// <param name="inputFrame">今フレームの方向入力。</param>
	/// <param name="cancelSetting">現在技が許可しているキャンセル設定。</param>
	/// <returns>Jump Cancel 成立時の Decision。成立しない場合は空 Decision。</returns>
	static PlayerActionDecision DecideJumpCancelAction(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const AttackCancelSettingData& cancelSetting);
	/// <summary>
	/// ジャンプ移行中の状態を処理し、攻撃入力があれば地上攻撃で上書きする。
	/// </summary>
	/// <param name="state">現在の JumpStartup 状態と actionFrame を持つ StateComponent。</param>
	/// <param name="inputFrame">今フレームの入力履歴。</param>
	/// <param name="commandBuffer">先行入力として保存された攻撃候補。</param>
	/// <returns>攻撃、実ジャンプ、または JumpStartup 継続の Decision。</returns>
	static PlayerActionDecision DecideJumpStartupAction(
		const StateComponent& state,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer);
	/// <summary>
	/// キャンセル不可などの制限がない時に、入力と接地状態から通常行動を選ぶ。
	/// </summary>
	/// <param name="state">接地状態などを確認する StateComponent。</param>
	/// <param name="velocity">空中時の上昇・落下を確認する VelocityComponent。</param>
	/// <param name="inputFrame">今フレームの入力履歴。</param>
	/// <param name="commandBuffer">攻撃入力から作られた先行入力候補。</param>
	/// <returns>通常状態から採用する PlayerActionState。</returns>
	static PlayerActionDecision DecideNeutralAction(
		const StateComponent& state,
		const VelocityComponent& velocity,
		const InputHistoryFrame& inputFrame,
		const CommandBufferComponent* commandBuffer);
	/// <summary>
	/// テンキー方向がしゃがみ入力を含むか判定する。
	/// </summary>
	/// <param name="direction">判定するテンキー方向。</param>
	/// <returns>1 / 2 / 3 の下方向成分を含む入力なら true。</returns>
	static bool HasCrouchDirection(int direction);
	/// <summary>
	/// テンキー方向が横移動を含むか判定する。
	/// </summary>
	/// <param name="direction">判定するテンキー方向。</param>
	/// <returns>左または右入力を含んでいれば true。</returns>
	static bool HasHorizontalMoveDirection(int direction);
	/// <summary>
	/// 指定 ActionState がジャンプ移行フレーム中か判定する。
	/// </summary>
	/// <param name="actionState">判定する PlayerActionState。</param>
	/// <returns>いずれかの JumpStartup 状態なら true。</returns>
	static bool IsJumpStartupAction(PlayerActionState actionState);
	/// <summary>
	/// ジャンプ移行 ActionState を、対応する実ジャンプ ActionState に変換する。
	/// </summary>
	/// <param name="actionState">変換元の JumpStartup 状態。</param>
	/// <returns>対応する Jump 状態。JumpStartup 以外の場合は Fall。</returns>
	static PlayerActionState ConvertJumpStartupToJump(PlayerActionState actionState);
	/// <summary>
	/// CommandBufferComponent 内の有効な攻撃候補から、新しいものを優先して 1 つ選ぶ。
	/// </summary>
	/// <param name="commandBuffer">検索対象の先行入力候補。</param>
	/// <param name="state">発動条件の地上/空中判定に使う現在状態。</param>
	/// <param name="currentFrameNumber">今フレームの入力履歴番号。</param>
	/// <param name="outAttackSlotId">選ばれた攻撃スロット ID の書き込み先。</param>
	/// <param name="outCommandAcceptedFrame">選ばれたコマンド成立フレームの書き込み先。</param>
	/// <returns>実行できる攻撃候補があれば true。</returns>
	static bool TrySelectBufferedAttack(
		const CommandBufferComponent* commandBuffer,
		const StateComponent& state,
		int currentFrameNumber,
		std::string& outAttackSlotId,
		int& outCommandAcceptedFrame);
	/// <summary>
	/// 先行入力候補が、実行する瞬間の地上/空中状態に合っているか確認する。
	/// </summary>
	/// <param name="usableState">攻撃データ側で指定された発動可能状態。</param>
	/// <param name="state">現在の Player 状態。</param>
	/// <returns>今の状態で発動できるなら true。</returns>
	static bool IsBufferedAttackUsableInCurrentState(AttackUsableState usableState, const StateComponent& state);
	/// <summary>
	/// 現在の攻撃が、発生フレーム以降まで進んでいるか確認する。
	/// </summary>
	/// <param name="state">現在の actionFrame を持つ StateComponent。</param>
	/// <param name="hitBox">現在実行中の攻撃スロットを持つ HitBoxComponent。</param>
	/// <param name="attackData">スロットから AttackData を探す CharacterAttackDataComponent。</param>
	/// <returns>発生中または後隙中なら true。技データが見つからない場合は false。</returns>
	static bool HasCurrentAttackReachedActiveFrame(
		const StateComponent& state,
		const HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData);
	/// <summary>
	/// 指定 ActionState が攻撃中の状態か判定する。
	/// </summary>
	/// <param name="actionState">判定する PlayerActionState。</param>
	/// <returns>地上攻撃または空中攻撃なら true。</returns>
	static bool IsAttackActionState(PlayerActionState actionState);
	/// <summary>
	/// 現在技が指定 actionFrame でキャンセル可能か確認する。
	/// </summary>
	/// <param name="attack">現在実行中の技データ。</param>
	/// <param name="actionFrame">攻撃ボタンを押したフレームを 0 とする内部経過フレーム。</param>
	/// <returns>キャンセル設定が有効で、現在フレームが範囲内なら true。</returns>
	static bool IsAttackCancelWindowActive(const AttackData& attack, int actionFrame);
	/// <summary>
	/// キャンセル設定に指定種別が含まれているか確認する。
	/// </summary>
	/// <param name="cancelSetting">確認するキャンセル設定。</param>
	/// <param name="cancelType">探すキャンセル種別。</param>
	/// <returns>指定種別が許可されていれば true。</returns>
	static bool HasCancelType(const AttackCancelSettingData& cancelSetting, AttackCancelType cancelType);
	/// <summary>
	/// 次に出そうとしている技データから、キャンセル種別を取得する。
	/// </summary>
	/// <param name="attack">候補技の割り当てデータ。</param>
	/// <returns>通常技なら Normal、必殺技なら Special。不明な場合は Unknown。</returns>
	static AttackCancelType GetAttackCancelType(const CharacterAssignedAttackData& attack);
	/// <summary>
	/// CharacterAttackDataComponent から指定 slotId の技データを探す。
	/// </summary>
	/// <param name="attackData">検索対象の CharacterAttackDataComponent。</param>
	/// <param name="attackSlotId">検索する攻撃スロット ID。</param>
	/// <returns>見つかった技データ。存在しない場合は nullptr。</returns>
	static const CharacterAssignedAttackData* FindAssignedAttack(
		const CharacterAttackDataComponent* attackData,
		const std::string& attackSlotId);
	/// <summary>
	/// 指定 ActionState が、終了またはキャンセルまで他行動へ移れない状態か判定する。
	/// </summary>
	/// <param name="actionState">判定する PlayerActionState。</param>
	/// <returns>キャンセル不可管理が必要な状態なら true。</returns>
	static bool IsLockedAction(PlayerActionState actionState);
	/// <summary>
	/// 現在の ActionState が持続時間を終えているか確認する。
	/// </summary>
	/// <param name="state">ActionState と actionFrame を持つ StateComponent。</param>
	/// <returns>行動が終了していれば true。</returns>
	static bool IsActionFinished(const StateComponent& state);
	/// <summary>
	/// 指定攻撃スロットから、攻撃全体の総フレーム数を計算する。
	/// </summary>
	/// <param name="attackData">キャラクターに割り当てられた技データ。</param>
	/// <param name="attackSlotId">実行する攻撃 slotId。</param>
	/// <returns>発生フレーム番号、持続、後隙から計算した総フレーム数。取得できない場合は 0。</returns>
	static int CalculateAttackTotalFrames(const CharacterAttackDataComponent* attackData, const std::string& attackSlotId);
	/// <summary>
	/// 行動遷移後に、バトルカメラが Player の Y 移動を追うべきかを決める。
	/// </summary>
	/// <param name="nextActionState">遷移後の PlayerActionState。</param>
	/// <param name="isGrounded">遷移時点で接地している場合は true。</param>
	/// <param name="previousMode">遷移前に保持していたカメラ Y 追従モード。</param>
	/// <returns>遷移後に StateComponent へ保存する CameraYFollowMode。</returns>
	static CameraYFollowMode DecideCameraYFollowMode(
		PlayerActionState nextActionState,
		bool isGrounded,
		CameraYFollowMode previousMode);
	/// <summary>
	/// 決定した ActionState を StateComponent に反映し、必要なら actionFrame を 0 に戻す。
	/// </summary>
	/// <param name="state">更新する StateComponent。</param>
	/// <param name="hitBox">攻撃開始時に currentAttack を更新する HitBoxComponent。</param>
	/// <param name="attackData">攻撃開始時に合計フレームを取得する CharacterAttackDataComponent。</param>
	/// <param name="commandBuffer">採用済みコマンドを消費する CommandBufferComponent。</param>
	/// <param name="decision">採用する ActionState と再開始フラグ。</param>
	static void ApplyActionState(
		StateComponent& state,
		HitBoxComponent* hitBox,
		const CharacterAttackDataComponent* attackData,
		CommandBufferComponent* commandBuffer,
		const PlayerActionDecision& decision);
	/// <summary>
	/// 採用したコマンド候補を CommandBufferComponent から消す。
	/// </summary>
	/// <param name="commandBuffer">消費対象の CommandBufferComponent。</param>
	/// <param name="decision">採用した攻撃スロットと成立フレームを持つ決定情報。</param>
	static void ConsumeBufferedCommand(CommandBufferComponent* commandBuffer, const PlayerActionDecision& decision);
};
