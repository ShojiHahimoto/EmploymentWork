#pragma once

#include <SimpleMath.h>

#include <string>
#include <vector>

/// <summary>
/// 1 部位分のプリセット姿勢回転を保持する。
/// </summary>
struct PosePresetBoneData
{
	// MotionSkeletonDefinition 側の編集用部位名。
	std::string boneName;

	// 保存・適用時に正とするローカル Quaternion 回転。
	DirectX::SimpleMath::Quaternion localRotation = DirectX::SimpleMath::Quaternion::Identity;

	// 旧 rotationEulerDegrees 読み込み互換と UI 表示確認用の Euler 回転。
	DirectX::SimpleMath::Vector3 localRotationEulerDegrees = DirectX::SimpleMath::Vector3::Zero;
};

/// <summary>
/// 1 つの全身姿勢プリセットを保持する。
/// </summary>
struct PosePresetData
{
	// ファイルの特定に使う拡張子なしのID。
	std::string presetId;
	// プリセット一覧に表示する名前。ファイル名とは独立して保持する。
	std::string displayName;
	// 編集用部位名とローカル回転の組。
	std::vector<PosePresetBoneData> bones;
};

class PosePresetStore
{
public:
	/// <summary>保存済みプリセット ID の一覧を assets/PosePreset から取得する。</summary>
	/// <returns>拡張子なしのプリセット ID 一覧。</returns>
	static std::vector<std::string> ListPresetIds();

	/// <summary>指定 ID の姿勢プリセットを読み込む。</summary>
	/// <param name="presetId">assets/PosePreset 配下の拡張子なし ID。</param>
	/// <param name="outPreset">読み込んだプリセットの書き込み先。</param>
	/// <returns>回転を読み込めた部位が1つ以上ある場合はtrue。</returns>
	static bool LoadPreset(const std::string& presetId, PosePresetData& outPreset);

	/// <summary>姿勢プリセットを assets/PosePreset 配下へ保存する。</summary>
	/// <param name="presetId">保存先の拡張子なし ID。</param>
	/// <param name="preset">保存するプリセット。</param>
	/// <returns>保存に成功した場合は true。</returns>
	static bool SavePreset(const std::string& presetId, const PosePresetData& preset);

	/// <summary>新規保存に使う ASCII の安全なプリセット ID を作成する。</summary>
	/// <returns>未使用の pose_XXXX 形式のID。連番を使い切った場合はpose_overflow。</returns>
	static std::string CreateUniquePresetId();

	/// <summary>表示名が既存プリセットと重複しているか確認する。</summary>
	/// <param name="displayName">確認する表示名。</param>
	/// <returns>同じ表示名のプリセットが既に存在する場合は true。</returns>
	static bool DisplayNameExists(const std::string& displayName);

	/// <summary>指定 ID のプリセットファイルが既に存在するか確認する。</summary>
	/// <param name="presetId">確認する拡張子なし ID。</param>
	/// <returns>同名プリセットが存在する場合は true。</returns>
	static bool Exists(const std::string& presetId);

	/// <summary>ファイル名として危険な文字を含まないプリセット ID か確認する。</summary>
	/// <param name="presetId">確認するプリセット ID。</param>
	/// <returns>保存 ID として使える場合は true。</returns>
	static bool IsValidPresetId(const std::string& presetId);
};
