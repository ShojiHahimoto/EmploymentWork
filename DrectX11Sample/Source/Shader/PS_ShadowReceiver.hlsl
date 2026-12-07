#include "ShadowReceiver.hlsli"

Texture2D<float> shadowMap : register(t0);
SamplerComparisonState shadowSampler : register(s0);

/// <summary>光源深度との比較から床へ合成する影の濃さを求める。</summary>
/// <param name="input">光源視点のクリップ座標を持つ受影面の入力。</param>
/// <returns>影の濃さをアルファに持つ黒色。</returns>
float4 PSMain(ReceiverVertex input) : SV_TARGET
{
	// ライトのクリップ座標を影マップのUVと比較用の深度に変換する。
	const float3 projected = input.lightPosition.xyz / input.lightPosition.w;
	const float2 uv = projected.xy * float2(0.5f, -0.5f) + 0.5f;
	float visibility = 1.0f;

	// 影マップの範囲内のみ深度を比較し、範囲外は遮蔽なしとする。
	if (all(uv >= 0.0f) && all(uv <= 1.0f) && projected.z >= 0.0f && projected.z <= 1.0f)
	{
		visibility = shadowMap.SampleCmpLevelZero(shadowSampler, uv, projected.z - shadowSettings.x);
	}

	return float4(0.0f, 0.0f, 0.0f, (1.0f - shadowSettings.y) * (1.0f - visibility));
}
