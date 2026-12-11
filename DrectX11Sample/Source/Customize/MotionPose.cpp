#include "Customize/MotionPose.h"
#include "Data/MotionSkeletonDefinition.h"
#include "Data/KeyframeSearch.h"
#include <DirectXMath.h>
#include <algorithm>
#include <cmath>

using namespace DirectX;
using namespace DirectX::SimpleMath;

bool MotionPose::GetBoneWorldMatrix(const SkeletonPose& pose, int boneIndex,
	const Matrix& objectWorld, Matrix& worldMatrix)
{
	if (boneIndex < 0 || static_cast<size_t>(boneIndex) >= pose.boneModelMatrices.size())
		return false;
	worldMatrix = pose.boneModelMatrices[boneIndex] * objectWorld;
	return true;
}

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

void MotionPose::ApplyMotionData(
	SkeletonPose& pose,
	const MotionData& motion,
	int frame,
	const ModelResource& model)
{
	ApplyMotionData(pose, motion, frame, model, nullptr);
}

void MotionPose::ApplyMotionData(
	SkeletonPose& pose,
	const MotionData& motion,
	int frame,
	const ModelResource& model,
	const SkeletonPose* basePose, bool returnToBase, const SkeletonPose* endPose)
{
	// バインド姿勢で初期化し、同じ骨数の基準姿勢があれば下地に使う。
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

	// 各トラックを実ボーンに対応付け、評価したローカル姿勢を反映する。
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

const char* MotionPose::GetAttackBaseMotionId(AttackUsableState usableState)
{
	return usableState == AttackUsableState::Air ? "Common/JumpLoop" : "Common/Idle";
}

int MotionPose::GetAttackBasePoseFrame(AttackUsableState usableState, const MotionData& motion)
{
	if (usableState != AttackUsableState::Air)
	{
		return 0;
	}

	// 全ボーンの姿勢キーを比較し、最後に姿勢が置かれたフレームを選ぶ。
	int lastPoseFrame = 0;
	for (const auto& track : motion.boneTracks)
	{
		if (!track.keyframes.empty())
		{
			lastPoseFrame = std::max(lastPoseFrame, track.keyframes.back().frame);
		}
	}

	return lastPoseFrame;
}

Matrix MotionPose::CreateLocalMatrix(const BonePose& pose)
{
	return Matrix::CreateScale(pose.localScale)
		* Matrix::CreateFromQuaternion(pose.localRotation)
		* Matrix::CreateTranslation(pose.localPosition);
}
