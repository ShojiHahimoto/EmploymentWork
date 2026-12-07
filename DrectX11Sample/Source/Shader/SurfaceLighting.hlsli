struct SurfaceVertex
{
	// ラスタライズに使う変換済み位置。
	float4 position : SV_POSITION;
	// 材質テクスチャをサンプルする座標。
	float2 uv : TEXCOORD0;
	// 照明計算に使うワールド空間の法線。
	float3 normal : NORMAL;
	// 材質色に乗算するRGBA。
	float4 tint : COLOR;
	// 局所光の距離と方向を計算するワールド座標。
	float3 worldPosition : TEXCOORD1;
};

cbuffer SurfaceLighting : register(b1)
{
	// xyzは局所光の位置、wは距離減衰の基準距離。
	float4 localLight;
	// xyzは視線方向を求めるためのワールド空間のカメラ位置。
	float4 cameraPosition;
	// 成分順に環境光、局所拡散光、鏡面反射の強さ、鏡面反射の指数。
	float4 lightingStrength;
};

/// <summary>表面から局所光への方向と距離減衰率を求める。</summary>
/// <param name="worldPosition">計算対象の表面位置。</param>
/// <param name="falloff">距離減衰率の格納先。</param>
/// <returns>表面から局所光へ向かう方向。</returns>
float3 DirectionToLight(float3 worldPosition, out float falloff)
{
	// ライトまでの距離から減衰率を求め、ライト方向を正規化する。
	const float3 offset = localLight.xyz - worldPosition;
	const float distanceSquared = dot(offset, offset);
	falloff = rcp(1.0f + distanceSquared / (localLight.w * localLight.w));
	return offset * rsqrt(max(distanceSquared, 0.0001f));
}
