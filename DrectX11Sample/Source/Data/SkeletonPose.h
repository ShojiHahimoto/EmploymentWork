#pragma once

#include <SimpleMath.h>
#include <string>
#include <vector>

/// <summary>
/// 1 ボーン分のローカル姿勢を保持する。
/// </summary>
struct BonePose
{
	// 実親ボーンに対する位置。
	DirectX::SimpleMath::Vector3 localPosition = DirectX::SimpleMath::Vector3::Zero;
	// 実親ボーンに対する回転。
	DirectX::SimpleMath::Quaternion localRotation = DirectX::SimpleMath::Quaternion::Identity;
	// 実親ボーンに対する各軸の拡縮倍率。
	DirectX::SimpleMath::Vector3 localScale = DirectX::SimpleMath::Vector3::One;
};

/// <summary>
/// 所有者から独立した現在スケルトン姿勢。編集画面でも Component なしで保持できる。
/// </summary>
struct SkeletonPose
{
	// 現在の骨格を初期化したモデルのリソースキー。
	std::string sourceModelKey;

	// 実ボーン番号順のローカル姿勢。
	std::vector<BonePose> bonePoses;

	// 親子階層を反映した、実ボーン番号順のモデル空間行列。
	std::vector<DirectX::SimpleMath::Matrix> boneModelMatrices;

	// 頂点のボーン番号とウェイトから参照する描画用の変形行列。
	std::vector<DirectX::SimpleMath::Matrix> skinningMatrices;

	// 現在のモデルに対する骨格の初期化が済んでいればtrue。
	bool initialized = false;

};
