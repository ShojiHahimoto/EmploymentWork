#include "SurfaceLighting.hlsli"

/// <summary>局所光の加算描画用の鏡面反射を求める。</summary>
/// <param name="input">補間したワールド位置と法線。</param>
/// <returns>反射のRGBと0のアルファ。</returns>
float4 PSMain(SurfaceVertex input) : SV_TARGET
{
	// 局所光の反射がカメラ方向に近いほど強いハイライトを作る。
	const float3 normal = normalize(input.normal);
	float falloff;
	const float3 towardLight = DirectionToLight(input.worldPosition, falloff);
	const float3 towardCamera = normalize(cameraPosition.xyz - input.worldPosition);
	const float3 reflected = reflect(-towardLight, normal);
	const float facing = saturate(dot(normal, towardLight));
	const float highlight = pow(saturate(dot(reflected, towardCamera)), lightingStrength.w);
	// 表側への入射と距離減衰を掛け、加算描画用の反射成分を返す。
	const float specular = highlight * facing * falloff * lightingStrength.z;
	return float4(specular.xxx, 0.0f);
}
