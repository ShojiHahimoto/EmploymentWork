#include "Customize/MotionPose.h"
#include "Data/MotionSkeletonDefinition.h"
#include "Data/KeyframeSearch.h"
#include <DirectXMath.h>
#include <algorithm>
#include <cmath>

using namespace DirectX;
using namespace DirectX::SimpleMath;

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
bool MotionPose::GetBoneWorldMatrix(const SkeletonPose& pose, int boneIndex,
	const Matrix& objectWorld, Matrix& worldMatrix)
{
	if (boneIndex < 0 || static_cast<size_t>(boneIndex) >= pose.boneModelMatrices.size())
		return false;
	worldMatrix = pose.boneModelMatrices[boneIndex] * objectWorld;
	return true;
}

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
bool MotionPose::WorldToLocalPose(const SkeletonPose& pose, const ModelResource& model,
	int boneIndex, const Matrix& objectWorld, const Matrix& worldMatrix, BonePose& localPose)
{
	//ボーンを取得
	const auto& bones = model.GetBones();
	//取得できばければfalse
	if (boneIndex < 0 || static_cast<size_t>(boneIndex) >= bones.size())
		return false;
	//親のワールド行列を取得
	Matrix parentWorld = objectWorld;
	const int parent = bones[boneIndex].parentIndex;
	//取得したのボーンが親 or ボーンが取得できなければfalse
	if (parent >= 0 && !GetBoneWorldMatrix(pose, parent, objectWorld, parentWorld))
		return false;
	const float determinant = parentWorld.Determinant();
	if (!std::isfinite(determinant) || std::abs(determinant) < 1e-12f)
		return false;
	//親の逆行列をかけて、ローカル行列に変換
	Matrix local = worldMatrix * parentWorld.Invert();
	BonePose result;
	if (!local.Decompose(result.localScale, result.localRotation, result.localPosition))
		return false;
	result.localRotation.Normalize();
	localPose = result;
	return true;
}

/// <summary>ModelResource の bind pose を GameObject ごとの現在姿勢へコピーする。</summary>
/// <param name="pose">初期化する姿勢 Component。
/// 初期化する GameObject ごとの姿勢 Component。</param>
/// <param name="model">初期ボーン姿勢を持つ ModelResource。</param>
/// <param name="modelKey">初期化元として記録するモデルキー。
/// 初期化元として記録する ModelResource キー。</param>
/// <returns>ボーンが存在し、初期化できた場合は true。</returns>
/// <remarks>SkeletonPose を ModelResource の bind pose で初期化する。</remarks>
bool MotionPose::InitializeSkeletonPose(
	SkeletonPose& pose,
	const ModelResource& model,
	const std::string& modelKey)
{
	const std::vector<ModelBone>& bones = model.GetBones();
	if (bones.empty())
	{
		pose.sourceModelKey.clear();
		pose.bonePoses.clear();
		pose.boneModelMatrices.clear();
		pose.skinningMatrices.clear();
		pose.initialized = false;
		return false;
	}

	pose.sourceModelKey = modelKey;
	pose.bonePoses.resize(bones.size());
	pose.boneModelMatrices.assign(bones.size(), Matrix::Identity);
	pose.skinningMatrices.assign(bones.size(), Matrix::Identity);
	ResetPoseToBindPose(pose, model);
	UpdateSkinningMatrices(pose, model);
	pose.initialized = true;

	return true;
}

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
bool MotionPose::SetBoneLocalEulerRotationDegrees(
	SkeletonPose& pose,
	const ModelResource& model,
	const std::string& boneName,
	const Vector3& eulerDegrees)
{
	const int boneIndex = model.FindBoneIndex(boneName);
	if (boneIndex < 0 || static_cast<size_t>(boneIndex) >= pose.bonePoses.size())
	{
		return false;
	}

	const float pitch = XMConvertToRadians(eulerDegrees.x);
	const float yaw = XMConvertToRadians(eulerDegrees.y);
	const float roll = XMConvertToRadians(eulerDegrees.z);
	pose.bonePoses[boneIndex].localRotation = Quaternion::CreateFromYawPitchRoll(yaw, pitch, roll);
	pose.bonePoses[boneIndex].localRotation.Normalize();

	return true;
}

/// <summary>現在ローカル姿勢から親子階層を反映した行列を作り、Renderer 用のスキニング行列を更新する。</summary>
/// <param name="pose">計算結果を書き込む姿勢 Component。</param>
/// <param name="model">親子階層と offsetMatrix を持つ ModelResource。
/// ボーン階層と offsetMatrix を持つ ModelResource。</param>
/// <remarks>首への回転分配は行列にだけ反映し、編集・保存用のローカル姿勢は変更しない。</remarks>
void MotionPose::UpdateSkinningMatrices(SkeletonPose& pose, const ModelResource& model)
{
	const std::vector<ModelBone>& bones = model.GetBones();
	if (bones.empty() || pose.bonePoses.size() != bones.size())
	{
		return;
	}

	pose.boneModelMatrices.assign(bones.size(), Matrix::Identity);
	pose.skinningMatrices.assign(bones.size(), Matrix::Identity);

	// 実ボーンの親子関係を確認し、頭の基準姿勢からの回転を首の座標系で取り出す。
	const int headIndex = model.FindBoneIndex("mixamorig:Head");
	const int neckIndex = model.FindBoneIndex("mixamorig:Neck");
	Matrix neckShare = Matrix::Identity;
	Matrix headCompensation = Matrix::Identity;
	const bool splitHeadRotation = headIndex >= 0 && neckIndex >= 0
		&& bones[headIndex].parentIndex == neckIndex;
	if (splitHeadRotation)
	{
		constexpr float NeckRotationShare = 20.0f / 55.0f;
		const Matrix bindHead = Matrix::CreateFromQuaternion(bones[headIndex].bindLocalRotation);
		const Matrix posedHead = Matrix::CreateFromQuaternion(pose.bonePoses[headIndex].localRotation);
		const Quaternion headDelta = Quaternion::CreateFromRotationMatrix(bindHead.Transpose() * posedHead);

		// 首には差分の一部を加え、頭にはその逆を加えて最終的な向きを保つ。
		neckShare = Matrix::CreateFromQuaternion(Quaternion::Slerp(Quaternion::Identity, headDelta, NeckRotationShare));
		headCompensation = neckShare.Transpose();
	}

	// ModelResource は親を先に登録する。15部位の編集用階層ではなく、全ボーンを含む実階層で FK を行う。
	// 計算結果はローカル空間。本体 Transform を含む実ワールド変換は GetBoneWorldMatrix で行う。
	for (size_t boneIndex = 0; boneIndex < bones.size(); ++boneIndex)
	{
		Matrix localMatrix = CreateLocalMatrix(pose.bonePoses[boneIndex]);
		const int parentIndex = bones[boneIndex].parentIndex;

		// 回転だけを差し替える。首と頭のローカル位置は元のまま親の回転に追従させる。
		if (splitHeadRotation && (static_cast<int>(boneIndex) == neckIndex || static_cast<int>(boneIndex) == headIndex))
		{
			const Vector3 translation = localMatrix.Translation();
			if (static_cast<int>(boneIndex) == neckIndex)
			{
				const auto& neck = pose.bonePoses[boneIndex];
				localMatrix = Matrix::CreateScale(neck.localScale) * neckShare
					* Matrix::CreateFromQuaternion(neck.localRotation);
			}
			else
			{
				localMatrix *= headCompensation;
			}
			localMatrix.Translation(translation);
		}

		//親がいる場合親の行列をかける。親から登録しているため、親の行列にはすでにさらに上の親からの変換結果が適応されている
		if (parentIndex >= 0 && static_cast<size_t>(parentIndex) < pose.boneModelMatrices.size())
		{
			pose.boneModelMatrices[boneIndex] = localMatrix * pose.boneModelMatrices[parentIndex];
		}
		else
		{
			pose.boneModelMatrices[boneIndex] = localMatrix;
		}

		// offsetMatrix は bind pose の逆変換、boneWorldMatrices は現在姿勢。
		// 頂点は bind 空間 -> bone 空間 -> 現在姿勢の順に変換される。
		pose.skinningMatrices[boneIndex] = bones[boneIndex].offsetMatrix * pose.boneModelMatrices[boneIndex];
	}
}

/// <summary>基準姿勢からの回転をモデル空間で鏡映し、対象ボーンへ移す。</summary>
/// <param name="rotation">入力ボーンの現在回転。</param>
/// <param name="sourceBind">入力ボーンの基準回転。</param>
/// <param name="sourceParent">入力側の親の基準軸。</param>
/// <param name="targetBind">対象ボーンの基準回転。</param>
/// <param name="targetParent">対象側の親の基準軸。</param>
/// <returns>対象ボーンのローカル回転。</returns>
Quaternion MotionPose::MirrorRotation(const Quaternion& rotation,
	const Quaternion& sourceBind, const Matrix& sourceParent,
	const Quaternion& targetBind, const Matrix& targetParent)
{
	const Matrix reflection = Matrix::CreateScale(-1.0f, 1.0f, 1.0f);
	// 基準との差分をモデル空間で反射する。
	const Matrix delta = Matrix::CreateFromQuaternion(sourceBind).Transpose() * Matrix::CreateFromQuaternion(rotation);
	const Matrix mirrored = reflection * sourceParent.Transpose() * delta * sourceParent * reflection;
	const Matrix local = Matrix::CreateFromQuaternion(targetBind) * targetParent * mirrored * targetParent.Transpose();
	auto result = Quaternion::CreateFromRotationMatrix(local);
	result.Normalize();
	return result;
}

/// <summary>左右のボーンを交換し、中央ボーンを含むローカル姿勢を鏡映する。</summary>
/// <param name="source">書き換えない元の姿勢。</param>
/// <param name="destination">鏡映後の姿勢の出力先。元の姿勢とは別インスタンス。</param>
/// <param name="model">基準姿勢と実ボーン階層。</param>
void MotionPose::MirrorPose(const SkeletonPose& source, SkeletonPose& destination, const ModelResource& model)
{
	const auto& bones = model.GetBones();
	destination.bonePoses = source.bonePoses;
	if (source.bonePoses.size() != bones.size())
	{
		return;
	}

	// 親の基準軸を親から子の順で作る。
	std::vector<Matrix> bases(bones.size());
	const auto parentBasis = [&](size_t index)
	{
		const int parent = bones[index].parentIndex;
		return parent >= 0 ? bases[parent] : Matrix::Identity;
	};
	for (size_t index = 0; index < bones.size(); ++index)
	{
		bases[index] = Matrix::CreateFromQuaternion(bones[index].bindLocalRotation) * parentBasis(index);
	}

	for (size_t target = 0; target < bones.size(); ++target)
	{
		// Left/Rightの対応がなければ自分自身を鏡映する。
		auto name = bones[target].name;
		const auto left = name.find("Left");
		const auto right = name.find("Right");
		int other = -1;
		if (left != std::string::npos)
		{
			other = model.FindBoneIndex(name.replace(left, 4, "Right"));
		}
		else if (right != std::string::npos)
		{
			other = model.FindBoneIndex(name.replace(right, 5, "Left"));
		}
		const size_t index = other >= 0 ? static_cast<size_t>(other) : target;
		const auto& input = source.bonePoses[index];
		const auto from = parentBasis(index);
		const auto to = parentBasis(target);
		auto& output = destination.bonePoses[target];
		output.localRotation = MirrorRotation(input.localRotation, bones[index].bindLocalRotation, from,
			bones[target].bindLocalRotation, to);

		// 平行移動も基準からの差分だけを鏡映する。
		auto offset = Vector3::TransformNormal(input.localPosition - bones[index].bindLocalPosition, from);
		offset.x = -offset.x;
		output.localPosition = bones[target].bindLocalPosition + Vector3::TransformNormal(offset, to.Transpose());
	}
}

/// <summary>現在姿勢をモデル読み込み時の bind pose へ戻す。</summary>
/// <param name="pose">リセットする姿勢 Component。
/// リセットする姿勢。</param>
/// <param name="model">bind pose を持つ ModelResource。
/// 初期姿勢を持つモデル。</param>
/// <remarks>ローカル姿勢を bind pose へ戻す。行列は別途更新する。</remarks>
void MotionPose::ResetPoseToBindPose(SkeletonPose& pose, const ModelResource& model)
{
	const std::vector<ModelBone>& bones = model.GetBones();
	pose.bonePoses.resize(bones.size());

	for (size_t boneIndex = 0; boneIndex < bones.size(); ++boneIndex)
	{
		pose.bonePoses[boneIndex].localPosition = bones[boneIndex].bindLocalPosition;
		pose.bonePoses[boneIndex].localRotation = bones[boneIndex].bindLocalRotation;
		pose.bonePoses[boneIndex].localScale = bones[boneIndex].bindLocalScale;
	}
}

/// <summary>指定 MotionData の指定フレームを SkeletonPose に反映する。</summary>
/// <param name="pose">変更する姿勢 Component。</param>
/// <param name="motion">適用するモーションデータ。</param>
/// <param name="frame">再生する 0 始まりフレーム。</param>
/// <param name="model">ボーン名検索と bind pose 取得に使う ModelResource。</param>
void MotionPose::ApplyMotionData(
	SkeletonPose& pose,
	const MotionData& motion,
	int frame,
	const ModelResource& model)
{
	ApplyMotionData(pose, motion, frame, model, nullptr);
}

/// <summary>指定 MotionData を、別姿勢を下地にして SkeletonPose へ反映する。</summary>
/// <param name="pose">変更する姿勢 Component。</param>
/// <param name="motion">適用するモーションデータ。</param>
/// <param name="frame">再生する 0 始まりフレーム。</param>
/// <param name="model">ボーン名検索と bind pose 取得に使う ModelResource。</param>
/// <param name="basePose">開始・終了と未指定ボーンに使う基準姿勢。nullptrならbind pose。</param>
/// <param name="returnToBase">trueの場合末尾フレーム以降は基準姿勢に向けて保管する。最終フレームにキーがある場合キーを優先する。ループ再生では無視する。
/// 非ループの末尾キー以降を最終フレームまでに基準姿勢へ戻す場合true。端点の実キーを優先し、ループ再生では無視する。</param>
/// <remarks>指定MotionDataを下地姿勢から補間し、指定時は末尾から下地へ戻す。</remarks>
void MotionPose::ApplyMotionData(
	SkeletonPose& pose,
	const MotionData& motion,
	int frame,
	const ModelResource& model,
	const SkeletonPose* basePose, bool returnToBase, const SkeletonPose* endPose)
{
	ResetPoseToBindPose(pose, model);
	if (basePose && basePose->bonePoses.size() == pose.bonePoses.size())
	{
		pose.bonePoses = basePose->bonePoses;
	}

	// 終端専用の姿勢は末尾補間だけに使う。開始時やキー間の基準は変えない。
	const bool useEndPose = endPose && returnToBase && !motion.looping
		&& endPose->bonePoses.size() == pose.bonePoses.size();
	if (useEndPose)
	{
		int tailStart = 0;
		for (const auto& track : motion.boneTracks)
		{
			if (!track.keyframes.empty())
			{
				tailStart = std::max(tailStart, track.keyframes.back().frame);
			}
		}

		// ルートなどキーのない骨も、末尾区間で終了姿勢へ補間する。
		if (frame > tailStart)
		{
			const int span = std::max(1, motion.totalFrames - 1 - tailStart);
			const float rate = std::clamp(static_cast<float>(frame - tailStart) / span, 0.0f, 1.0f);
			for (size_t index = 0; index < pose.bonePoses.size(); ++index)
			{
				auto& bone = pose.bonePoses[index];
				const auto& end = endPose->bonePoses[index];
				bone.localPosition = Vector3::Lerp(bone.localPosition, end.localPosition, rate);
				bone.localRotation = Quaternion::Slerp(bone.localRotation, end.localRotation, rate);
				bone.localScale = Vector3::Lerp(bone.localScale, end.localScale, rate);
			}
		}
	}

	for (const MotionBoneTrackData& track : motion.boneTracks)
	{
		const int boneIndex = MotionSkeleton::FindModelBoneIndex(model, track.boneName);
		if (boneIndex < 0 || static_cast<size_t>(boneIndex) >= pose.bonePoses.size())
		{
			continue;
		}

		const bool afterLast = useEndPose && !track.keyframes.empty() && frame > track.keyframes.back().frame;
		const BonePose& bindPose = useEndPose && basePose ? basePose->bonePoses[boneIndex] : pose.bonePoses[boneIndex];
		if (afterLast)
		{
			// 位置キーがない腰も、最後に表示した位置から終了姿勢へ移す。
			const int lastKey = track.keyframes.back().frame;
			const int span = std::max(1, motion.totalFrames - 1 - lastKey);
			const float rate = std::clamp(static_cast<float>(frame - lastKey) / span, 0.0f, 1.0f);
			const BonePose start = SampleBoneTrack(track, bindPose, lastKey, motion.totalFrames, false);
			const auto& end = endPose->bonePoses[boneIndex];
			auto& bone = pose.bonePoses[boneIndex];
			bone.localPosition = Vector3::Lerp(start.localPosition, end.localPosition, rate);
			bone.localRotation = Quaternion::Slerp(start.localRotation, end.localRotation, rate);
			bone.localRotation.Normalize();
			bone.localScale = Vector3::Lerp(start.localScale, end.localScale, rate);
			continue;
		}

		pose.bonePoses[boneIndex] = SampleBoneTrack(track, bindPose, frame, motion.totalFrames, motion.looping, returnToBase);
	}
}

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
BonePose MotionPose::SampleBoneTrack(
	const MotionBoneTrackData& track,
	const BonePose& bindPose,
	int frame,
	int totalFrames,
	bool looping, bool returnToBase)
{
	BonePose result = bindPose;
	if (track.keyframes.empty())
	{
		return result;
	}

	const int clampedTotalFrames = std::max(1, totalFrames);
	if (looping)
	{
		frame %= clampedTotalFrames;
		if (frame < 0)
		{
			frame += clampedTotalFrames;
		}
	}

	auto [previousKey, nextKey] = KeyframeSearch::FindNeighbors(track.keyframes, frame);

	//ループの処理
	if (looping)
	{
		if (!previousKey)
		{
			previousKey = &track.keyframes.back();
		}
		if (!nextKey)
		{
			nextKey = &track.keyframes.front();
		}

		//最後のキーより後ろのフレームは、次のループの最初のキーへ保管する
		const bool crossesLoop = previousKey->frame > nextKey->frame;
		const int frameSpan = crossesLoop
			? std::max(1, (clampedTotalFrames - previousKey->frame) + nextKey->frame)
			: std::max(1, nextKey->frame - previousKey->frame);
		const int frameOffset = crossesLoop && frame < nextKey->frame
			? (clampedTotalFrames - previousKey->frame) + frame
			: frame - previousKey->frame;
		const float t = previousKey == nextKey
			? 0.0f
			: std::clamp(static_cast<float>(frameOffset) / static_cast<float>(frameSpan), 0.0f, 1.0f);

		if (previousKey->hasPosition && nextKey->hasPosition)
		{
			result.localPosition = Vector3::Lerp(previousKey->localPosition, nextKey->localPosition, t);
		}
		else if (previousKey->hasPosition)
		{
			result.localPosition = previousKey->localPosition;
		}

		if (previousKey->hasRotation && nextKey->hasRotation)
		{
			result.localRotation = Quaternion::Slerp(previousKey->localRotation, nextKey->localRotation, t);
			result.localRotation.Normalize();
		}
		else if (previousKey->hasRotation)
		{
			result.localRotation = previousKey->localRotation;
		}

		if (previousKey->hasScale && nextKey->hasScale)
		{
			result.localScale = Vector3::Lerp(previousKey->localScale, nextKey->localScale, t);
		}
		else if (previousKey->hasScale)
		{
			result.localScale = previousKey->localScale;
		}

		return result;
	}

	//非ループの処理
	if (!previousKey)
	{
		previousKey = &track.keyframes.front();
	}
	if (!nextKey)
	{
		nextKey = &track.keyframes.back();
	}

	// 最初のキーより前は、待機姿勢から最初のキーへ補間する。
	// これにより、1F目に明示的に待機姿勢を置く必要がなくなる。
	if (frame < track.keyframes.front().frame)
	{
		const MotionBoneKeyframeData& firstKey = track.keyframes.front();
		const int frameSpan = std::max(1, firstKey.frame + 1);
		const float t = std::clamp(static_cast<float>(frame + 1) / static_cast<float>(frameSpan), 0.0f, 1.0f);

		if (firstKey.hasPosition)
		{
			result.localPosition = Vector3::Lerp(bindPose.localPosition, firstKey.localPosition, t);
		}

		if (firstKey.hasRotation)
		{
			result.localRotation = Quaternion::Slerp(bindPose.localRotation, firstKey.localRotation, t);
			result.localRotation.Normalize();
		}

		if (firstKey.hasScale)
		{
			result.localScale = Vector3::Lerp(bindPose.localScale, firstKey.localScale, t);
		}

		return result;
	}

	if (returnToBase && frame > track.keyframes.back().frame)
	{
		const auto& last = track.keyframes.back();
		const int span = std::max(1, clampedTotalFrames - 1 - last.frame);
		const float t = std::clamp(static_cast<float>(frame - last.frame) / span, 0.0f, 1.0f);

		if (last.hasPosition)
		{
			result.localPosition = Vector3::Lerp(last.localPosition, bindPose.localPosition, t);
		}

		if (last.hasRotation)
		{
			result.localRotation = Quaternion::Slerp(last.localRotation, bindPose.localRotation, t);
			result.localRotation.Normalize();
		}

		if (last.hasScale)
		{
			result.localScale = Vector3::Lerp(last.localScale, bindPose.localScale, t);
		}

		return result;
	}

	//キーフレーム間は前のキーと後ろのキーで補完する
	const int frameSpan = std::max(1, nextKey->frame - previousKey->frame);
	const float t = std::clamp(static_cast<float>(frame - previousKey->frame) / static_cast<float>(frameSpan), 0.0f, 1.0f);

	if (previousKey->hasPosition && nextKey->hasPosition)
	{
		result.localPosition = Vector3::Lerp(previousKey->localPosition, nextKey->localPosition, t);
	}
	else if (previousKey->hasPosition)
	{
		result.localPosition = previousKey->localPosition;
	}

	if (previousKey->hasRotation && nextKey->hasRotation)
	{
		result.localRotation = Quaternion::Slerp(previousKey->localRotation, nextKey->localRotation, t);
		result.localRotation.Normalize();
	}
	else if (previousKey->hasRotation)
	{
		result.localRotation = previousKey->localRotation;
	}

	if (previousKey->hasScale && nextKey->hasScale)
	{
		result.localScale = Vector3::Lerp(previousKey->localScale, nextKey->localScale, t);
	}
	else if (previousKey->hasScale)
	{
		result.localScale = previousKey->localScale;
	}

	return result;
}

/// <summary>技の発動条件から、固定の開始・終了姿勢を選ぶ。</summary>
/// <param name="usableState">技データの地上・空中条件。
/// 技の地上・空中発動条件。</param>
/// <returns>基準モーションのID。姿勢はその0Fを使用する。
/// 空中はCommon/JumpLoop、それ以外はCommon/Idle。基準姿勢には0Fを使う。</returns>
/// <remarks>技の発動条件に対応する端点姿勢のモーションIDを返す。</remarks>
const char* MotionPose::GetAttackBaseMotionId(AttackUsableState usableState)
{
	return usableState == AttackUsableState::Air ? "Common/JumpLoop" : "Common/Idle";
}

/// <summary>ローカル姿勢の拡縮・回転・移動を行列へ合成する。</summary>
/// <param name="pose">行列化する姿勢。</param>
/// <returns>ローカル変換行列。</returns>
Matrix MotionPose::CreateLocalMatrix(const BonePose& pose)
{
	return Matrix::CreateScale(pose.localScale)
		* Matrix::CreateFromQuaternion(pose.localRotation)
		* Matrix::CreateTranslation(pose.localPosition);
}
