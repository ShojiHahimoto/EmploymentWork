#include "ShadowReceiver.hlsli"

/// <summary>床の受影面を描画座標と光源座標へ変換する。</summary>
/// <param name="id">床を構成する0から5までの頂点番号。</param>
/// <returns>描画と影マップ参照に使う頂点属性。</returns>
ReceiverVertex VSMain(uint id : SV_VertexID)
{
	// 頂点番号から二枚の三角形を作り、床のXZ範囲に配置する。
	const float2 corners[6] = {
		float2(0, 0), float2(0, 1), float2(1, 0),
		float2(1, 0), float2(0, 1), float2(1, 1)
	};
	const float2 xz = floorBounds.xy + corners[id] * (floorBounds.zw - floorBounds.xy);
	const float4 worldPosition = float4(xz.x, -0.009f, xz.y, 1.0f);

	// 描画位置と、影の比較に使うライト側の位置を求める。
	ReceiverVertex output;
	output.position = mul(worldPosition, cameraViewProjection);
	output.lightPosition = mul(worldPosition, lightViewProjection);
	return output;
}
