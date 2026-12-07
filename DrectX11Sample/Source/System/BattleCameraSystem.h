#pragma once

#include "Component/CameraComponent.h"
#include "Component/TransformComponent.h"

class World;

class BattleCameraSystem
{
public:
	/// <summary>2 Player の位置から、バトル用メインカメラの Transform を更新する。</summary>
	/// <param name="world">ActiveCamera と BattlePlayerId を保持する World。</param>
	/// <param name="snap">補間せず追従先へ移す場合はtrue。</param>
	static void Update(World& world, bool snap = false);

	/// <summary>指定 Z 平面上で、現在のカメラに映る X 範囲を計算する。</summary>
	/// <param name="camera">FOV とアスペクト比を持つ CameraComponent。</param>
	/// <param name="cameraTransform">カメラ位置を持つ TransformComponent。</param>
	/// <param name="targetPlaneZ">表示範囲を求めたい対象平面の Z 座標。</param>
	/// <param name="outMinX">表示可能な最小 X の書き込み先。</param>
	/// <param name="outMaxX">表示可能な最大 X の書き込み先。</param>
	/// <returns>有効な表示範囲を計算できた場合は true。</returns>
	static bool CalculateVisibleXRange(
		const CameraComponent& camera,
		const TransformComponent& cameraTransform,
		float targetPlaneZ,
		float& outMinX,
		float& outMaxX);

private:
	/// <summary>
	/// カメラの FOV、アスペクト比、対象 Z 平面までの距離から、画面半分の横幅を計算する。
	/// </summary>
	/// <param name="camera">FOV とアスペクト比を持つ CameraComponent。</param>
	/// <param name="cameraZ">画角計算に使うカメラのZ座標。</param>
	/// <param name="targetPlaneZ">表示範囲を求めたい対象平面の Z 座標。</param>
	/// <returns>対象平面上で画面半分に相当する X 幅。</returns>
	static float CalculateVisibleHalfWidth(
		const CameraComponent& camera,
		float cameraZ,
		float targetPlaneZ);
	/// <summary>
	/// ステージ外が画面に映らないよう、カメラ X 座標をステージ内に丸める。
	/// </summary>
	/// <param name="targetCameraX">追従計算から求めたカメラ X 座標。</param>
	/// <param name="visibleHalfWidth">対象平面上で画面半分に相当する X 幅。</param>
	/// <returns>ステージ端を越えないカメラ X 座標。</returns>
	static float ClampCameraXToStage(float targetCameraX, float visibleHalfWidth);
};
