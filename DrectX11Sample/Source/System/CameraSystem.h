#pragma once

#include "Component/CameraComponent.h"
#include "Component/TransformComponent.h"

class CameraSystem
{
public:
	// DirectX 左手座標系に合わせ、カメラの前方向は +Z とする。
	static constexpr DirectX::SimpleMath::Vector3 LocalForward = DirectX::SimpleMath::Vector3(0.0f, 0.0f, 1.0f);
	static constexpr DirectX::SimpleMath::Vector3 LocalUp = DirectX::SimpleMath::Vector3(0.0f, 1.0f, 0.0f);

	/// <summary>カメラの透視投影設定を更新する。</summary>
	/// <param name="camera">設定の書き込み先。</param>
	/// <param name="fovYDegrees">垂直画角。単位は度。</param>
	/// <param name="aspectRatio">描画幅を高さで割った比率。</param>
	/// <param name="nearClip">カメラから手前のクリップ面までの距離。</param>
	/// <param name="farClip">カメラから奥のクリップ面までの距離。</param>
	static void SetPerspective(
		CameraComponent& camera,
		float fovYDegrees,
		float aspectRatio,
		float nearClip,
		float farClip);

	/// <summary>透視投影の縦横比を更新する。</summary>
	/// <param name="camera">設定の書き込み先。</param>
	/// <param name="aspectRatio">新しい幅と高さの比率。</param>
	static void SetAspectRatio(CameraComponent& camera, float aspectRatio);

	/// <summary>描画に使うビュー行列と投影行列を更新する。</summary>
	/// <param name="camera">行列の書き込み先。</param>
	/// <param name="cameraTransform">ワールド変換更新済みのカメラ座標と回転。</param>
	static void Update(CameraComponent& camera, const TransformComponent& cameraTransform);

private:
	/// <summary>カメラのワールド姿勢をビュー行列に変換する。</summary>
	/// <param name="cameraTransform">ワールド位置と回転を持つカメラ変換。</param>
	/// <returns>左手座標系のビュー行列。</returns>
	static DirectX::SimpleMath::Matrix CreateViewMatrix(const TransformComponent& cameraTransform);
	/// <summary>カメラ設定から透視投影行列を求める。</summary>
	/// <param name="camera">投影設定を持つカメラ。</param>
	/// <returns>左手座標系の透視投影行列。</returns>
	static DirectX::SimpleMath::Matrix CreateProjectionMatrix(const CameraComponent& camera);
};
