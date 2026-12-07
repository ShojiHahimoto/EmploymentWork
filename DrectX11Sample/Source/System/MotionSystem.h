#pragma once

#include "Component/SkeletonPoseComponent.h"
#include "Customize/MotionPose.h"
#include "Component/MotionPlayerComponent.h"
#include "Core/GameObject.h"
#include "Data/AttackData.h"
#include <optional>
#include "Data/MotionData.h"
#include "Resource/ModelResource.h"

#include <SimpleMath.h>

#include <string>

class World;
struct CharacterAttackDataComponent;
struct HitBoxComponent;
struct StateComponent;

/// <summary>
/// ModelResource のボーン情報と GameObject ごとの姿勢 Component から、描画用スキニング行列を作る。
/// </summary>
class MotionSystem
{
public:
	/// <summary>モデル付き GameObject の姿勢 Component を初期化し、毎フレーム描画用スキニング行列へ更新する。</summary>
	/// <param name="world">モデルと骨格姿勢を持つ対象World。</param>
	/// <param name="syncState">対戦状態から再生対象を同期する場合はtrue。演出は明示したモーションを使う。</param>
	/// <param name="presentationAttack">演出再生用の技データ。待機や通常対戦ではnullptr。</param>
	static void Update(World& world, bool syncState = true, const AttackData* presentationAttack = nullptr);
	/// <summary>対戦プレイヤーの姿勢から床へ接触する高さを計算する。</summary>
	/// <param name="world">対戦World。</param>
	/// <param name="predict">trueなら再生状態を変更せず、接触判定前の床位置を測る。</param>
	/// <param name="syncState">対戦ステートとモーションを同期する場合はtrue。</param>
	static void EvaluateBattleFloor(World& world, bool predict, bool syncState = true);
	/// <summary>
	/// MotionData の全身見た目オフセットキーから、指定フレームの描画用オフセットを補間する。
	/// </summary>
	/// <param name="motion">参照する MotionData。</param>
	/// <param name="frame">取得する 0 始まりフレーム。</param>
	/// <returns>Transform には反映しない、モデル描画だけに使うオフセット。</returns>
	static DirectX::SimpleMath::Vector3 SampleRootOffset(const MotionData& motion, int frame);
	/// <summary>投げの描画用Zを補間し、拘束の最終フレームでゼロに戻す。</summary>
	/// <param name="motion">役別のモーション。</param>
	/// <param name="frame">内部フレーム。</param>
	/// <param name="totalFrames">この役の再生尺。</param>
	/// <returns>モデルと影に加えるZ。</returns>
	static float SampleThrowDepth(const MotionData& motion, int frame, int totalFrames);

private:
	/// <summary>モーション姿勢を評価し、必要に応じて床接触の高さを測る。</summary>
	/// <param name="world">対象World。</param>
	/// <param name="syncState">対戦ステートに再生を同期する場合はtrue。</param>
	/// <param name="presentationAttack">演出用の攻撃データ。対戦ではnullptr。</param>
	/// <param name="measureFloor">対戦プレイヤーの床接触を測る場合はtrue。</param>
	/// <param name="predict">評価を一時コピー上で行う場合はtrue。</param>
	static void UpdatePose(World& world, bool syncState, const AttackData* presentationAttack,
		bool measureFloor, bool predict);
	/// <summary>
	/// 現在の PlayerActionState と実行中攻撃スロットから MotionPlayerComponent の再生対象を更新する。
	/// </summary>
	/// <param name="world">State / HitBox / CharacterAttackData を取得する World。</param>
	/// <param name="objectId">同期対象の GameObject ID。</param>
	/// <param name="player">更新する MotionPlayerComponent。</param>
	/// <param name="currentPose">遷移時にブレンド元として使う現在姿勢。</param>
	static void SyncMotionPlayerFromState(
		World& world,
		GameObjectId objectId,
		MotionPlayerComponent& player,
		const SkeletonPoseComponent& currentPose);
	/// <summary>
	/// CharacterAttackDataComponent から指定 slotId の技データを探す。
	/// </summary>
	/// <param name="attackData">検索対象の CharacterAttackDataComponent。</param>
	/// <param name="attackSlotId">検索する攻撃スロット ID。</param>
	/// <returns>見つかった割り当て技。存在しない場合は nullptr。</returns>
	static const CharacterAssignedAttackData* FindAssignedAttack(
		const CharacterAttackDataComponent* attackData,
		const std::string& attackSlotId);
	/// <summary>
	/// PlayerActionState に対応する汎用 MotionData ID を取得する。
	/// </summary>
	/// <param name="state">確認する PlayerActionState と補助状態。</param>
	/// <returns>Common Motion の ID。未対応の場合は空文字。</returns>
	static const char* GetCommonMotionDataId(const StateComponent& state);
	/// <summary>
	/// モーション遷移時のブレンドフレーム数を取得する。全体設定が無効なら即時に切り替える。
	/// </summary>
	/// <param name="previousActionState">遷移前の PlayerActionState。</param>
	/// <param name="nextActionState">遷移後の PlayerActionState。</param>
	/// <returns>ブレンドするフレーム数。0 の場合は即時切り替え。</returns>
	static int GetMotionBlendFrames(PlayerActionState previousActionState, PlayerActionState nextActionState);
	/// <summary>
	/// モーション切り替え直前に表示されていた姿勢を保存し、必要ならブレンドを開始する。
	/// </summary>
	/// <param name="player">ブレンド情報を書き込む MotionPlayerComponent。</param>
	/// <param name="currentPose">遷移直前に SkeletonPoseComponent が保持していた表示中姿勢。</param>
	/// <param name="previousActionState">遷移前の PlayerActionState。</param>
	/// <param name="nextActionState">遷移後の PlayerActionState。</param>
	static void StartMotionBlend(
		MotionPlayerComponent& player,
		const SkeletonPoseComponent& currentPose,
		PlayerActionState previousActionState,
		PlayerActionState nextActionState);
	/// <summary>
	/// MotionData ID が攻撃モーション用の保存領域を指しているかを判定する。
	/// </summary>
	/// <param name="motionDataId">確認する MotionData ID。</param>
	/// <returns>Attack/ から始まる攻撃モーションの場合は true。</returns>
	static bool IsAttackMotionDataId(const std::string& motionDataId);
	/// <summary>
	/// 指定 ActionState が攻撃中か確認する。
	/// </summary>
	/// <param name="actionState">判定する PlayerActionState。</param>
	/// <returns>地上攻撃または空中攻撃なら true。</returns>
	static bool IsAttackActionState(PlayerActionState actionState);
	/// <summary>MotionPlayerComponent が指定する MotionData を読み込み、現在フレームの姿勢を反映する。</summary>
	/// <param name="pose">評価した姿勢の書き込み先。</param>
	/// <param name="player">再生対象と現在フレームを保持する再生状態。</param>
	/// <param name="model">ボーン階層とバインド姿勢を持つモデル。</param>
	/// <param name="actionBase">行動用の基準姿勢。通常モーションでは指定しない。</param>
	/// <param name="swapThrowExit">投げ側の解除時に向きが反転する場合はtrue。</param>
	/// <param name="throwMirrored">成立中の投げ姿勢を鏡映する場合はtrue。</param>
	/// <returns>モーションを取得して姿勢へ反映できた場合はtrue。</returns>
	static bool ApplyMotionPlayer(SkeletonPoseComponent& pose, MotionPlayerComponent& player,
		const ModelResource& model, std::optional<AttackUsableState> actionBase,
		bool swapThrowExit = false, bool throwMirrored = false);

	/// <summary>
	/// 遷移先として計算済みの姿勢を、遷移直前姿勢から指定フレーム数で補間する。
	/// </summary>
	/// <param name="targetPose">遷移先姿勢が入っている SkeletonPoseComponent。ここへブレンド後姿勢を書き戻す。</param>
	/// <param name="blendFromBonePoses">遷移直前に画面へ出ていたボーン姿勢配列。</param>
	/// <param name="blendFrame">ブレンド開始からの経過フレーム。</param>
	/// <param name="blendDurationFrames">ブレンドに使う総フレーム数。</param>
	static void BlendBonePoses(
		SkeletonPoseComponent& targetPose,
		const std::vector<BonePose>& blendFromBonePoses,
		int blendFrame,
		int blendDurationFrames);
	/// <summary>
	/// MotionData の総フレームとループ設定を見て、次フレームの再生位置へ進める。
	/// </summary>
	/// <param name="player">再生フレームを更新する MotionPlayerComponent。</param>
	/// <param name="motion">総フレームとループ設定を持つ MotionData。</param>
	static void AdvanceMotionFrame(MotionPlayerComponent& player, const MotionData& motion);
	/// <summary>
	/// GPU スキニング確認用に、右腕系ボーンへ小さなフレームベース回転を与える。
	/// </summary>
	/// <param name="pose">変更する姿勢 Component。</param>
	/// <param name="model">右腕ボーン名を検索する ModelResource。</param>
	static void ApplyDebugPose(SkeletonPoseComponent& pose, const ModelResource& model);
};
