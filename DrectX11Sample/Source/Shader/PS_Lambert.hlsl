Texture2D albedo : register(t0);
SamplerState surfaceSampler : register(s0);

#include "SurfaceLighting.hlsli"

/// <summary>静的な面の材質色に環境光と拡散光を適用する。</summary>
/// <param name="input">補間したワールド位置、法線、UVと色。</param>
/// <returns>照明を反映した不透明なRGBA。</returns>
float4 PSMain(SurfaceVertex input) : SV_TARGET
{
	// 法線に対する固定光と、距離減衰を含む局所光を見積もる。
	const float3 towardLight = normalize(float3(0.0f, 0.8f, -0.5f));
	const float3 normal = normalize(input.normal);
	const float diffuse = saturate(dot(normal, towardLight));
	float falloff;
	const float3 towardLocal = DirectionToLight(input.worldPosition, falloff);
	const float localDiffuse = saturate(dot(normal, towardLocal)) * falloff;
	// 環境光と拡散光を合成し、テクスチャ色と面の色に掛ける。
	const float intensity = lightingStrength.x + 0.17f * diffuse + lightingStrength.y * localDiffuse;
	return float4(albedo.Sample(surfaceSampler, input.uv).rgb * input.tint.rgb * intensity, 1.0f);
}
