#include "ModelSkinning.hlsli"

Texture2D albedo : register(t0);
Texture2D normalMap : register(t1);
SamplerState materialSampler : register(s0);

struct Surface
{
	float4 position : SV_POSITION;
	float3 normal : NORMAL;
	float2 uv : TEXCOORD;
	float3 viewPosition : TEXCOORD1;
	float3 viewNormal : TEXCOORD2;
};

/// <summary>法線マップを視点空間へ変換する。</summary>
/// <param name="input">視点空間の位置と法線、材質UV。</param>
/// <returns>正規化した視点空間法線。変換できない場合は補間法線。</returns>
float3 SurfaceNormal(Surface input)
{
	// 視点空間の位置とUVの微分から、接線軸を作るための変化量を取得する。
	const float3 n = normalize(input.viewNormal);
	const float3 dpdx = ddx(input.viewPosition);
	const float3 dpdy = ddy(input.viewPosition);
	const float2 duvdx = ddx(input.uv);
	const float2 duvdy = ddy(input.uv);
	const float determinant = duvdx.x * duvdy.y - duvdx.y * duvdy.x;
	const float3 encoded = normalMap.Sample(materialSampler, input.uv).rgb;
	// 法線マップが空かUVが退化している場合は頂点法線を使う。
	if (!any(encoded) || abs(determinant) < 1e-12)
	{
		return n;
	}

	const float3 tangent = (dpdx * duvdy.y - dpdy * duvdx.y) * sign(determinant);
	const float3 bitangent = (dpdy * duvdx.x - dpdx * duvdy.x) * sign(determinant);
	const float3 projected = tangent - n * dot(n, tangent);
	if (dot(projected, projected) < 1e-12)
	{
		return n;
	}

	// 接線を直交化し、従接線にUVの反転を反映して法線マップを変換する。
	const float3 t = normalize(projected);
	const float3 perpendicular = cross(n, t);
	const float3 b = perpendicular * (dot(perpendicular, bitangent) < 0 ? -1 : 1);
	const float3 mapped = encoded * 2 - 1;
	return normalize(t * mapped.x + b * mapped.y + n * mapped.z);
}

/// <summary>拡散色と幅の広い鏡面反射からサテン調の金属色を作る。</summary>
/// <param name="input">視点空間の位置と法線、材質UV。</param>
/// <returns>モデル色と不透明度を反映したRGBA。</returns>
float4 PSMain(Surface input) : SV_TARGET
{
	float3 n = SurfaceNormal(input);
	float3 v = normalize(-input.viewPosition);
	float3 reflected = reflect(-v, n);
	// Broad studio strips reflected in a satin finish rather than baked into the albedo.
	float key = pow(saturate(dot(reflected, normalize(float3(-0.42, 0.72, 0.55)))), 9);
	float fill = pow(saturate(dot(reflected, normalize(float3(0.84, 0.36, -0.3)))), 5);
	// 拡散色に二方向の反射を加え、モデル色を適用する。
	float diffuse = saturate(dot(n, normalize(float3(-0.25, 0.7, 0.66))));
	float4 base = albedo.Sample(materialSampler, input.uv);
	float3 rgb = base.rgb * (0.47 + 0.48 * diffuse) + (0.49 * key + 0.24 * fill);
	return float4(rgb * modelColor.rgb, base.a * modelColor.a);
}
