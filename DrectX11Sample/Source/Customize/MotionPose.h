#pragma once

#include "Data/SkeletonPose.h"
#include "Data/MotionData.h"
#include "Data/AttackData.h"
#include "Resource/ModelResource.h"

/// <summary>
/// 編集と対戦で共有する姿勢計算。状態遷移や再生時計は変更しない。
/// </summary>
class MotionPose
{
public:
	/// <summary>計算済みボーン姿勢にモデル本体の変換を適用する。</summary>
	/// <param name="pose">階層計算済み姿勢。
	/// 階層計算済みの姿勢。</param>
	/// <param name="boneIndex">実ボーン番号。</param>
	/// <param name="objectWorld">本体の変換。
	/// モデル本体のワールド行列。</param>
	/// <param name="worldMatrix">結果の出力先。
	/// 取得結果。失敗時は変更しない。</param>
	/// <returns>取得できれば true。
	/// 有効なボーンなら true。</returns>
	/// <remarks>ボーンのモデル空間行列を実ワールド空間へ変換する。</remarks>
	static bool GetBoneWorldMatrix(const SkeletonPose& pose, int boneIndex,
		const DirectX::SimpleMath::Matrix& objectWorld, DirectX::SimpleMath::Matrix& worldMatrix);

	/// <summary>親の実ワールド変換を取り除き、ローカル姿勢を求める。</summary>
	/// <param name="pose">階層計算済み姿勢。
	/// 階層計算済みの姿勢。</param>
	/// <param name="model">実ボーン階層。
	/// 実際の親ボーン階層。</param>
	/// <param name="boneIndex">対象番号。
	/// 変換する実ボーン番号。</param>
	/// <param name="objectWorld">本体の変換。
	/// モデル本体のワールド行列。</param>
	/// <param name="worldMatrix">変換元。
	/// 変換する実ワールド行列。</param>
	/// <param name="localPose">成功時の出力先。
	/// 変換結果。失敗時は変更しない。</param>
	/// <returns>変換できれば true。
	/// 逆行列と姿勢分解が成立した場合は true。</returns>
	/// <remarks>実ワールド行列を親基準のローカル姿勢へ変換する。計算だけを行う。</remarks>
	static bool WorldToLocalPose(const SkeletonPose& pose, const ModelResource& model, int boneIndex,
		const DirectX::SimpleMath::Matrix& objectWorld, const DirectX::SimpleMath::Matrix& worldMatrix,
		BonePose& localPose);

	/// <summary>ModelResource の bind pose を GameObject ごとの現在姿勢へコピーする。</summary>
	/// <param name="pose">初期化する姿勢 Component。
	/// 初期化する GameObject ごとの姿勢 Component。</param>
	/// <param name="model">初期ボーン姿勢を持つ ModelResource。</param>
	/// <param name="modelKey">初期化元として記録するモデルキー。
	/// 初期化元として記録する ModelResource キー。</param>
	/// <returns>ボーンが存在し、初期化できた場合は true。</returns>
	/// <remarks>SkeletonPose を ModelResource の bind pose で初期化する。</remarks>
	static bool InitializeSkeletonPose(
		SkeletonPose& pose,
		const ModelResource& model,
		const std::string& modelKey);

	/// <summary>モーション編集やデバッグ確認用に、指定ボーンのローカル回転を直接設定する。</summary>
	/// <param name="pose">変更する姿勢 Component。
	/// 変更する GameObject ごとの姿勢 Component。</param>
	/// <param name="model">ボーン名検索に使う ModelResource。</param>
	/// <param name="boneName">対象ボーン名。
	/// 変更するボーン名。</param>
	/// <param name="eulerDegrees">degree 単位のローカル Euler 回転。
	/// 設定するローカル Euler 回転。</param>
	/// <returns>対象ボーンが見つかり、姿勢を変更できた場合は true。
	/// 対象ボーンが見つかり設定できた場合は true。</returns>
	/// <remarks>指定ボーンのローカル回転を Euler 角 degree で設定する。</remarks>
	static bool SetBoneLocalEulerRotationDegrees(
		SkeletonPose& pose,
		const ModelResource& model,
		const std::string& boneName,
		const DirectX::SimpleMath::Vector3& eulerDegrees);

	/// <summary>現在ローカル姿勢から親子階層を反映した行列を作り、Renderer 用のスキニング行列を更新する。</summary>
	/// <param name="pose">計算結果を書き込む姿勢 Component。</param>
	/// <param name="model">親子階層と offsetMatrix を持つ ModelResource。
	/// ボーン階層と offsetMatrix を持つ ModelResource。</param>
	/// <remarks>首への回転分配は行列にだけ反映し、編集・保存用のローカル姿勢は変更しない。</remarks>
	static void UpdateSkinningMatrices(SkeletonPose& pose, const ModelResource& model);
	/// <summary>左右のボーンを交換し、中央ボーンを含むローカル姿勢を鏡映する。</summary>
	/// <param name="source">書き換えない元の姿勢。</param>
	/// <param name="destination">鏡映後の姿勢の出力先。元の姿勢とは別インスタンス。</param>
	/// <param name="model">基準姿勢と実ボーン階層。</param>
	static void MirrorPose(const SkeletonPose& source, SkeletonPose& destination, const ModelResource& model);
	/// <summary>基準姿勢からの回転をモデル空間で鏡映し、対象ボーンへ移す。</summary>
	/// <param name="rotation">入力ボーンの現在回転。</param>
	/// <param name="sourceBind">入力ボーンの基準回転。</param>
	/// <param name="sourceParent">入力側の親の基準軸。</param>
	/// <param name="targetBind">対象ボーンの基準回転。</param>
	/// <param name="targetParent">対象側の親の基準軸。</param>
	/// <returns>対象ボーンのローカル回転。</returns>
	static DirectX::SimpleMath::Quaternion MirrorRotation(
		const DirectX::SimpleMath::Quaternion& rotation,
		const DirectX::SimpleMath::Quaternion& sourceBind, const DirectX::SimpleMath::Matrix& sourceParent,
		const DirectX::SimpleMath::Quaternion& targetBind, const DirectX::SimpleMath::Matrix& targetParent);

	/// <summary>指定 MotionData の指定フレームを SkeletonPose に反映する。</summary>
	/// <param name="pose">変更する姿勢 Component。</param>
	/// <param name="motion">適用するモーションデータ。</param>
	/// <param name="frame">再生する 0 始まりフレーム。</param>
	/// <param name="model">ボーン名検索と bind pose 取得に使う ModelResource。</param>
	static void ApplyMotionData(
		SkeletonPose& pose,
		const MotionData& motion,
		int frame,
		const ModelResource& model);

	/// <summary>モーションの指定フレームを、基準姿勢を使って評価する。</summary>
	/// <param name="pose">評価したローカル姿勢の書き込み先。</param>
	/// <param name="motion">評価するモーション。</param>
	/// <param name="frame">評価する0始まりのフレーム。</param>
	/// <param name="model">ボーン階層とバインド姿勢を持つモデル。</param>
	/// <param name="basePose">開始時と未指定ボーンの基準。未指定ならバインド姿勢。</param>
	/// <param name="returnToBase">非ループの末尾に補間区間を設ける場合はtrue。</param>
	/// <param name="endPose">末尾補間の専用目標。未指定なら通常の基準姿勢。</param>
	static void ApplyMotionData(
		SkeletonPose& pose,
		const MotionData& motion,
		int frame,
		const ModelResource& model,
		const SkeletonPose* basePose, bool returnToBase = false, const SkeletonPose* endPose = nullptr);

	/// <summary>技の発動条件から、固定の開始・終了姿勢を選ぶ。</summary>
	/// <param name="usableState">技データの地上・空中条件。
	/// 技の地上・空中発動条件。</param>
	/// <returns>基準モーションのID。姿勢はその0Fを使用する。
	/// 空中はCommon/JumpLoop、それ以外はCommon/Idle。</returns>
	/// <remarks>技の発動条件に対応する端点姿勢のモーションIDを返す。</remarks>
	static const char* GetAttackBaseMotionId(AttackUsableState usableState);

	/// <summary>攻撃の基準姿勢を取得するフレームを返す。</summary>
	/// <param name="usableState">攻撃を出せる状態。</param>
	/// <param name="motion">基準姿勢の取得元となるモーション。</param>
	/// <returns>空中では最後の姿勢キーのフレーム、それ以外やキーがない場合は0。</returns>
	static int GetAttackBasePoseFrame(AttackUsableState usableState, const MotionData& motion);

	/// <summary>現在姿勢をモデル読み込み時の bind pose へ戻す。</summary>
	/// <param name="pose">リセットする姿勢 Component。
	/// リセットする姿勢。</param>
	/// <param name="model">bind pose を持つ ModelResource。
	/// 初期姿勢を持つモデル。</param>
	/// <remarks>ローカル姿勢を bind pose へ戻す。行列は別途更新する。</remarks>
	static void ResetPoseToBindPose(SkeletonPose& pose, const ModelResource& model);

	/// <summary>1 ボーントラックから指定フレームのローカル姿勢を補間して取得する。</summary>
	/// <param name="track">参照するボーンキーフレーム配列。
	/// 時系列順のボーンキー。</param>
	/// <param name="bindPose">未指定成分と前後の補間に使う基準姿勢。モデルのbind poseに限らない。</param>
	/// <param name="frame">取得する 0 始まりフレーム。
	/// 内部0始まりの取得フレーム。非ループの開始基準は-1。</param>
	/// <param name="totalFrames">総フレーム数。非ループの終了基準はtotalFrames - 1。</param>
	/// <param name="looping">最後のキーから最初のキーへ補間する場合は true。
	/// 末尾と先頭をループ補間する場合true。</param>
	/// <param name="returnToBase">非ループの末尾キー以降を基準姿勢へ補間する場合true。falseなら末尾姿勢を維持する。</param>
	/// <returns>指定フレームにおける 1 ボーン分のローカル姿勢。
	/// 補間済みローカル姿勢。キーなしなら基準姿勢。</returns>
	/// <remarks>共通サンプリング。returnToBaseは攻撃の末尾から基準姿勢へ戻す場合に指定する。</remarks>
	static BonePose SampleBoneTrack(
		const MotionBoneTrackData& track,
		const BonePose& bindPose,
		int frame,
		int totalFrames,
		bool looping, bool returnToBase = false);

private:
	/// <summary>ローカル姿勢の拡縮・回転・移動を行列へ合成する。</summary>
	/// <param name="pose">行列化する姿勢。</param>
	/// <returns>ローカル変換行列。</returns>
	static DirectX::SimpleMath::Matrix CreateLocalMatrix(const BonePose& pose);
};
