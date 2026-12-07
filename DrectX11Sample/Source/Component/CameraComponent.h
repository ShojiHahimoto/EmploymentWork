#pragma once

#include "Component/Component.h"
#include <SimpleMath.h>

struct CameraComponent : public Component
{
	// 投影に使う垂直画角。単位は度。
	float fovYDegrees = 45.0f;
	// 投影先の幅を高さで割った比率。
	float aspectRatio = 16.0f / 9.0f;
	// 描画範囲の手前側を区切るカメラからの距離。
	float nearClip = 0.1f;
	// 描画範囲の奥側を区切るカメラからの距離。
	float farClip = 1000.0f;

	// カメラの位置と回転から作るワールド空間から視点空間への変換。
	DirectX::SimpleMath::Matrix viewMatrix = DirectX::SimpleMath::Matrix::Identity;
	// 画角とクリップ距離から作る視点空間からクリップ空間への変換。
	DirectX::SimpleMath::Matrix projectionMatrix = DirectX::SimpleMath::Matrix::Identity;
	// ビューと投影を合成した描画用変換。
	DirectX::SimpleMath::Matrix viewProjectionMatrix = DirectX::SimpleMath::Matrix::Identity;

	// trueの場合、次回のカメラ更新で投影行列を再計算する。
	bool projectionDirty = true;
};
