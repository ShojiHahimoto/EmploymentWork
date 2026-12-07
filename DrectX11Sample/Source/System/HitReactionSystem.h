#pragma once

#include "Core/GameObject.h"

#include <SimpleMath.h>

class World;
struct HitReactionRequest;
enum class CameraYFollowMode;
enum class DownMotionType;

class HitReactionSystem
{
public:
	/// <summary>HitResolveSystem が確定した被弾反応を、座標補正や吹き飛び Velocity へ変換する。</summary>
	/// <param name="world">被弾反応リクエストと対象 Component を保持する World。</param>
	static void Update(World& world);

private:
	/// <summary>
	/// 1 件の被弾反応リクエストを、地上バック、ダウン、空中吹き飛びのいずれかへ変換する。
	/// </summary>
	/// <param name="world">対象 Component を取得する World。</param>
	/// <param name="request">HitResolveSystem が積んだ被弾反応リクエスト。</param>
	static void ApplyReactionRequest(World& world, const HitReactionRequest& request);
	/// <summary>
	/// 防御側を後ろへ即時移動し、壁で下がれなかった不足分を攻撃側へ返す。
	/// </summary>
	/// <param name="world">対象 Component を取得する World。</param>
	/// <param name="request">攻撃側と防御側の GameObject ID を持つリクエスト。</param>
	/// <param name="backDistance">このヒット/ガードで確保したい距離。</param>
	static void ApplyNormalBack(World& world, const HitReactionRequest& request, float backDistance);
	/// <summary>
	/// 防御側が背面の壁に接している場合だけ、攻撃側を後ろへずらす。
	/// </summary>
	/// <param name="world">対象 Component を取得する World。</param>
	/// <param name="request">攻撃側と防御側の GameObject ID を持つリクエスト。</param>
	/// <param name="backDistance">画面端時に攻撃側へ返す距離。</param>
	static void ApplyCornerAttackerBack(World& world, const HitReactionRequest& request, float backDistance);
	/// <summary>
	/// 防御側をその場ダウンへ遷移させ、移動速度と攻撃情報を消す。
	/// </summary>
	/// <param name="world">対象 Component を取得する World。</param>
	/// <param name="defenderId">ダウンさせる Player GameObject ID。</param>
	/// <param name="downMotionType">Down 中に再生する見た目用モーション種別。</param>
	static void ApplyDown(World& world, GameObjectId defenderId, DownMotionType downMotionType);
	/// <summary>防御側を空中被弾へ移し、吹き飛び速度を設定する。</summary>
	/// <param name="world">両者の状態と座標を保持するWorld。</param>
	/// <param name="request">攻撃側と防御側を示す被弾反応要求。</param>
	/// <param name="baseVelocity">向き補正前の速度。Xは攻撃側から離れる方向の大きさ。</param>
	/// <param name="cameraYFollowMode">空中被弾中のカメラの縦追従区分。</param>
	static void ApplyAirBurst(
		World& world,
		const HitReactionRequest& request,
		const DirectX::SimpleMath::Vector3& baseVelocity,
		CameraYFollowMode cameraYFollowMode);
	/// <summary>
	/// AirHitstun の Player が地面に着いていれば、そのフレーム終端で Down へ遷移させる。
	/// </summary>
	/// <param name="world">対象 Component を取得する World。</param>
	static void ResolveLandedAirHitstun(World& world);
};
