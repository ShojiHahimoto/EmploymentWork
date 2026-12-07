#pragma once

#include "Component/StateComponent.h"
#include "Component/VelocityComponent.h"
#include "Data/CharacterData.h"
#include "Core/GameObject.h"

class World;
struct TransformComponent;

struct PlayerControlFrameResult
{
	// この更新で設定する水平移動量。
	float horizontalVelocity = 0.0f;
	// trueならX移動量を上書きし、falseなら既存値を維持する。
	bool setHorizontalVelocity = true;
	// この更新で設定する垂直移動量。
	float verticalVelocity = 0.0f;
	// trueならY移動量を上書きし、falseなら既存値を維持する。
	bool setVerticalVelocity = false;
};

class PlayerControlSystem
{
public:
	/// <summary>確定した行動をプレイヤーの移動量と描画方向へ反映する。</summary>
	/// <param name="world">プレイヤーの行動状態・基本性能・座標を保持するWorld。</param>
	static void Update(World& world);

private:
	/// <summary>
	/// 1体の Player に対して、今フレームの行動結果を Velocity に反映する。
	/// </summary>
	/// <param name="world">対象 Component を取得する World。</param>
	/// <param name="objectId">行動処理を行う Player GameObject の ID。</param>
	static void UpdatePlayer(World& world, GameObjectId objectId);
	/// <summary>
	/// 現在の PlayerActionState を読み、今フレームに Velocity へ書き込む値だけを作る。
	/// </summary>
	/// <param name="state">StateUpdateSystem が確定した Player の状態。</param>
	/// <param name="parameter">キャラクターごとの移動・ジャンプ調整値。</param>
	/// <returns>Velocity へ反映する今フレームの行動結果。</returns>
	static PlayerControlFrameResult ExecuteCurrentAction(const StateComponent& state, const CharacterParameterData& parameter);
	/// <summary>
	/// テンキー方向から横入力だけを取り出す。
	/// </summary>
	/// <param name="direction">判定するテンキー方向。</param>
	/// <returns>左なら -1、右なら 1、横入力なしなら 0。</returns>
	static float GetHorizontalInputFromDirection(int direction);
	/// <summary>
	/// 行動処理で作った結果を VelocityComponent へ反映する。
	/// </summary>
	/// <param name="velocity">変更する VelocityComponent。</param>
	/// <param name="result">今フレームの行動処理結果。</param>
	static void ApplyFrameResult(VelocityComponent& velocity, const PlayerControlFrameResult& result);
	/// <summary>対面方向に合わせてプレイヤーモデルの本体回転を更新する。</summary>
	/// <param name="state">論理上の対面方向を保持する状態。</param>
	/// <param name="transform">本体回転の書き込み先。</param>
	static void ApplyPlayerDirection(const StateComponent& state, TransformComponent& transform);
};
