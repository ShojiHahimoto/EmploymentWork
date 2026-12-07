#include "System/CameraSystem.h"

#include <DirectXMath.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace
{
	/// <summary>
	/// カメラ設定値が下限を下回らないように丸める。
	/// </summary>
	/// <param name="value">丸める値。</param>
	/// <param name="minValue">許可する最小値。</param>
	/// <returns>下限以上に補正された値。</returns>
	float ClampMin(float value, float minValue)
	{
		return (value < minValue) ? minValue : value;
	}
}

void CameraSystem::SetPerspective(
	CameraComponent& camera,
	float fovYDegrees,
	float aspectRatio,
	float nearClip,
	float farClip)
{
	// 設定値を下限以上に丸め、奥のクリップ面は手前の面より後ろに置く。
	camera.fovYDegrees = ClampMin(fovYDegrees, 1.0f);
	camera.aspectRatio = ClampMin(aspectRatio, 0.001f);
	camera.nearClip = ClampMin(nearClip, 0.001f);
	camera.farClip = ClampMin(farClip, camera.nearClip + 0.001f);

	// 新しい投影設定は次回のカメラ更新で行列に反映する。
	camera.projectionDirty = true;
}

void CameraSystem::SetAspectRatio(CameraComponent& camera, float aspectRatio)
{
	camera.aspectRatio = ClampMin(aspectRatio, 0.001f);
	camera.projectionDirty = true;
}

void CameraSystem::Update(CameraComponent& camera, const TransformComponent& cameraTransform)
{
	// ビューは現在の姿勢から作り、投影は設定が変わったときだけ作り直す。
	camera.viewMatrix = CreateViewMatrix(cameraTransform);

	if (camera.projectionDirty)
	{
		camera.projectionMatrix = CreateProjectionMatrix(camera);
		camera.projectionDirty = false;
	}

	// ワールド座標を視点空間、クリップ空間の順に変換する合成行列を保持する。
	camera.viewProjectionMatrix = camera.viewMatrix * camera.projectionMatrix;
}

Matrix CameraSystem::CreateViewMatrix(const TransformComponent& cameraTransform)
{
	const Vector3 eye = cameraTransform.worldPosition;

	// カメラの前方向と上方向をワールド空間に回す。
	const XMVECTOR rotation = XMLoadFloat4(&cameraTransform.worldRotation);
	const XMVECTOR forward = XMVector3Normalize(XMVector3Rotate(XMLoadFloat3(&LocalForward), rotation));
	const XMVECTOR up = XMVector3Normalize(XMVector3Rotate(XMLoadFloat3(&LocalUp), rotation));
	const XMVECTOR eyeVector = XMLoadFloat3(&eye);

	// カメラの位置を視点にして、前方向を向くビュー行列を作る。
	Matrix view;
	XMStoreFloat4x4(&view, XMMatrixLookToLH(eyeVector, forward, up));

	return view;
}

Matrix CameraSystem::CreateProjectionMatrix(const CameraComponent& camera)
{
	// 画角をラジアンに直し、縦横比と前後のクリップ距離を透視投影に反映する。
	const float fovRadians = XMConvertToRadians(camera.fovYDegrees);

	Matrix projection;
	XMStoreFloat4x4(
		&projection,
		XMMatrixPerspectiveFovLH(
			fovRadians,
			camera.aspectRatio,
			camera.nearClip,
			camera.farClip));

	return projection;
}
