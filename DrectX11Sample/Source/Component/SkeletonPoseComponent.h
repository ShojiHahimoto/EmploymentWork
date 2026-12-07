#pragma once

#include "Component/Component.h"
#include "Data/SkeletonPose.h"

/// <summary>
/// 対戦オブジェクトの姿勢とデバッグ再生情報を保持する。
/// </summary>
struct SkeletonPoseComponent : public Component, public SkeletonPose
{
	// 前回の表示姿勢を鏡映した場合はtrue。
	bool poseMirrored = false;
	// 前回の姿勢が成立投げに拘束されていた場合はtrue。
	bool poseWasThrow = false;
	// 前回の姿勢が成立中の投げ側だった場合はtrue。
	bool poseWasThrowAttacker = false;

	// デバッグビルドで再生姿勢がないとき、確認用ポーズを使う場合はtrue。
	bool enableDebugPose = false;

	// 確認用ポーズの時間変化を計算するフレームカウンター。
	int debugPoseFrame = 0;
};
