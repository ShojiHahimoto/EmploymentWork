#pragma once

#include "Component/TransformComponent.h"

struct DebugCameraControlState
{
	float yawDegrees = 0.0f;
	float pitchDegrees = 0.0f;
	bool hasPreviousMousePosition = false;
	int previousMouseX = 0;
	int previousMouseY = 0;
};

class DebugCameraControlSystem
{
public:
	/// <summary>
	/// アクティブウィンドウ判定を使って、デバッグカメラのマウス・キーボード操作を更新する。
	/// </summary>
	/// <param name="cameraTransform">操作対象のデバッグカメラ Transform。</param>
	/// <param name="state">前フレームマウス位置や角度を保持する操作状態。</param>
	static void Update(TransformComponent& cameraTransform, DebugCameraControlState& state);
	/// <summary>
	/// 入力有効フラグが true の時だけ、右クリック中のマウス回転と WASD/QE 移動を適用する。
	/// </summary>
	/// <param name="cameraTransform">操作対象のデバッグカメラ Transform。</param>
	/// <param name="state">前フレームマウス位置や角度を保持する操作状態。</param>
	/// <param name="inputEnabled">このフレームでデバッグカメラ入力を受け取るかどうか。</param>
	static void Update(TransformComponent& cameraTransform, DebugCameraControlState& state, bool inputEnabled);
};
