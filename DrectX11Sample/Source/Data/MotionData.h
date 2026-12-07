#pragma once

#include <SimpleMath.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

/// <summary>
/// 1 ボーンの指定フレームにおけるローカル姿勢キーを保持する。
/// </summary>
struct MotionBoneKeyframeData
{
	// モーション開始を 0 としたキーフレーム番号。
	int frame = 0;

	// true の場合だけ localPosition を現在姿勢へ反映する。
	bool hasPosition = false;
	// このフレームに指定した親ボーン基準の位置。
	DirectX::SimpleMath::Vector3 localPosition = DirectX::SimpleMath::Vector3::Zero;

	// true の場合だけ localRotation を現在姿勢へ反映する。
	bool hasRotation = false;
	// オイラー角形式のローカル回転。各軸の単位は度。
	DirectX::SimpleMath::Vector3 localRotationEulerDegrees = DirectX::SimpleMath::Vector3::Zero;
	// 補間と保存に使うローカル回転。
	DirectX::SimpleMath::Quaternion localRotation = DirectX::SimpleMath::Quaternion::Identity;

	// true の場合だけ localScale を現在姿勢へ反映する。
	bool hasScale = false;
	// このフレームに指定した各軸の拡縮倍率。
	DirectX::SimpleMath::Vector3 localScale = DirectX::SimpleMath::Vector3::One;
};

/// <summary>
/// 1 ボーン分のキーフレーム配列を保持する。
/// </summary>
struct MotionBoneTrackData
{
	// ModelResource 側のボーン名と対応する。
	std::string boneName;
	// 同じボーンの姿勢キーをフレーム順に保持する。
	std::vector<MotionBoneKeyframeData> keyframes;
};

/// <summary>
/// 汎用モーションの見た目だけをずらす全身オフセットキーを保持する。
/// </summary>
struct MotionRootOffsetKeyData
{
	// モーション開始を 0 としたキーフレーム番号。
	int frame = 0;

	// プレイヤー本体座標ではなく、モデル描画だけに加える見た目用オフセット。
	DirectX::SimpleMath::Vector3 offset = DirectX::SimpleMath::Vector3::Zero;
};

/// <summary>
/// assets/MotionData 配下の JSON 1 つに対応する自作モーションデータ。
/// </summary>
struct MotionData
{
	// ロードと保存で使う、拡張子を含まないモーションID。
	std::string motionDataId;
	// エディターで使う表示名。
	std::string displayName;
	// 先頭フレームを含む再生フレーム数。
	int totalFrames = 1;
	// trueなら末尾から先頭へ繰り返して再生する。
	bool looping = false;
	// ボーンごとのローカル姿勢トラック。
	std::vector<MotionBoneTrackData> boneTracks;
	// 本体の実座標と別に扱う、描画用の全身オフセットキー。
	std::vector<MotionRootOffsetKeyData> rootOffsetKeys;
};

class MotionDataManager
{
public:
	/// <summary>現在のシーンの準備済みモーションを取得する。</summary>
	/// <param name="motionDataId">参照するモーションID。</param>
	/// <returns>未準備または欠落している場合はnullptr。</returns>
	static const MotionData* GetMotionData(const std::string& motionDataId);
};
