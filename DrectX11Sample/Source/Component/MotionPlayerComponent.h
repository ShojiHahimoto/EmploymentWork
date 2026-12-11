#pragma once

#include "Component/Component.h"

#include "Component/SkeletonPoseComponent.h"
#include "Component/StateComponent.h"

#include <string>
#include <vector>

/// <summary>
/// GameObject が現在再生している MotionData と再生フレームを保持する。
/// </summary>
struct MotionPlayerComponent : public Component
{
	// 再生対象のモーションID。空文字は再生対象なし。
	std::string motionDataId;

	// 現在評価する0始まりの再生フレーム。
	int currentFrame = 0;

	// trueなら末尾に達した後で先頭から再生する。
	bool looping = true;

	// trueなら末尾の姿勢を保持する。
	bool holdFinalFrame = false;

	// 待機再生でループを強制するプレビュー設定。
	bool forceIdleLoop = false;

	// trueなら再生フレームを進め、falseなら現在フレームを保持する。
	bool playing = true;

	// 行動状態や技スロットに連動した再生ならtrue。
	bool stateDriven = false;

	// 行動連動の再生を最後に同期した行動状態。
	PlayerActionState boundActionState = PlayerActionState::Idle;

	// 再生に反映済みの被弾硬直の更新番号。
	unsigned int boundHitstunRevision = 0;

	// 技の切り替え検出に使う、最後に同期した技スロットID。
	std::string boundAttackSlotId;

	// 遷移ブレンドの開始元に使うローカルボーン姿勢。
	std::vector<BonePose> blendFromBonePoses;

	// 遷移ブレンド開始元の見た目オフセット。
	DirectX::SimpleMath::Vector3 blendFromRootOffset = DirectX::SimpleMath::Vector3::Zero;

	// 遷移ブレンド開始から進んだフレーム数。
	int blendFrame = 0;

	// 遷移先に到達するまでのフレーム数。0はブレンドなし。
	int blendDurationFrames = 0;

	// 遷移ブレンドを適用中ならtrue。
	bool blending = false;

	// モデル描画に加える全身オフセット。当たり判定は実座標を使う。
	DirectX::SimpleMath::Vector3 visualRootOffset = DirectX::SimpleMath::Vector3::Zero;
};
