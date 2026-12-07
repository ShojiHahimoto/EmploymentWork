cbuffer Surface : register(b0)
{
	matrix viewProjection;
	float4 origin;
	float4 edgeU;
	float4 edgeV;
	float4 normal;
	float4 tint;
};

#include "SurfaceLighting.hlsli"

/// <summary>2枚の三角形からなる静的な描画面を組み立てる。</summary>
/// <param name="id">面を構成する0から5までの頂点番号。</param>
/// <returns>画面位置と材質・照明用の属性。</returns>
SurfaceVertex VSMain(uint id : SV_VertexID)
{
	// 頂点番号から、原点と辺ベクトルで定まる平面を作る。
	const float2 corners[6] = {
		float2(0, 0), float2(0, 1), float2(1, 0),
		float2(1, 0), float2(0, 1), float2(1, 1)
	};
	const float2 corner = corners[id];
	const float3 position = origin.xyz + corner.x * edgeU.xyz + corner.y * edgeV.xyz;

	// 画面への位置と、テクスチャ・照明に使う面の情報を渡す。
	SurfaceVertex output;
	output.position = mul(float4(position, 1.0f), viewProjection);
	output.uv = corner * float2(edgeU.w, edgeV.w);
	output.normal = normal.xyz;
	output.tint = tint;
	output.worldPosition = position;
	return output;
}
