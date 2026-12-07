#pragma once

class World;

class EmbedResolveSystem
{
public:
	// プレイヤーの押し合い矩形が越えられないステージ左端のX座標。
	static constexpr float StageMinX = -45.0f;
	// プレイヤーの押し合い矩形が越えられないステージ右端のX座標。
	static constexpr float StageMaxX = 45.0f;

	/// <summary>壁、押し合い、必要に応じて従来の原点基準の床制約を解決する。</summary>
	/// <param name="world">対象World。</param>
	/// <param name="resolveLegacyGround">従来の原点基準の床制約も適用する場合はtrue。</param>
	static void Update(World& world, bool resolveLegacyGround = true);
	/// <summary>全姿勢に床の下限を適用し、実移動と見た目の接地を分けて解決する。</summary>
	/// <param name="world">床接触を評価済みの対戦World。</param>
	/// <param name="applyVisual">描画直前の補正も更新する場合はtrue。</param>
	static void ResolvePoseGround(World& world, bool applyVisual = true);
	/// <summary>
	/// 仮の地面判定として y <= 0 を接地扱いに補正する。
	/// </summary>
	/// <param name="world">接地補正対象の Component を取得する World。</param>
	static void ResolveTemporaryGround(World& world);
	/// <summary>左右の並びを保ち、プッシュボックスを壁際に並べる。</summary>
	/// <param name="world">選手を生成済みの対戦World。</param>
	/// <param name="rightWall">右壁に寄せる場合はtrue。</param>
	/// <param name="leftSide">左側に置くプレイヤー番号。</param>
	static void PlacePlayersAtWall(World& world, bool rightWall, int leftSide = 0);

private:
	/// <summary>
	/// Player の PushBox がステージ左右端を越えないよう補正する。
	/// </summary>
	/// <param name="world">補正対象の Component を取得する World。</param>
	static void ResolveWallBounds(World& world);
	/// <summary>
	/// Player の PushBox がメインカメラの画角外へ出ないよう補正する。
	/// </summary>
	/// <param name="world">補正対象の Component と ActiveCamera を保持する World。</param>
	static void ResolveCameraViewBounds(World& world);
	/// <summary>
	/// Player 同士の PushBox めり込みを横方向に解消する。
	/// </summary>
	/// <param name="world">補正対象の Component を取得する World。</param>
	static void ResolvePlayerPushBoxes(World& world);
};
