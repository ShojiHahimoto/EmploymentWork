#include "ModelSkinning.hlsli"

struct PS_INPUT
{
	float4 position : SV_POSITION;
	float3 normal : NORMAL;
	float2 uv : TEXCOORD;
	float3 viewPosition : TEXCOORD1;
	float3 viewNormal : TEXCOORD2;
};

/// <summary>モデル頂点を姿勢変形し、通常描画用の座標と材質情報を出力する。</summary>
/// <param name="input">位置・法線・UVとボーン情報を持つ頂点。</param>
/// <returns>ピクセルシェーダーへ補間して渡す頂点属性。</returns>
PS_INPUT VSMain(VS_INPUT input)
{
	PS_INPUT output;
	float4 localPosition = float4(input.position, 1.0f);
	float3 localNormal = input.normal;

	// 骨格変形が有効なら、頂点位置と法線を現在の姿勢に合わせる。
	if (skinningFlags.x != 0)
	{
		matrix skinMatrix = GetSkinMatrix(input);

		localPosition = mul(localPosition, skinMatrix);
		localNormal = normalize(mul(float4(localNormal, 0.0f), skinMatrix).xyz);
	}

	// 描画座標に変換し、材質計算用の視点空間位置と法線も渡す。
	output.position = mul(localPosition, worldViewProjection);
	output.normal = normalize(localNormal);
	output.uv = input.uv;
	output.viewPosition = mul(localPosition, worldView).xyz;
	output.viewNormal = mul(float4(localNormal, 0), worldView).xyz;
	return output;
}
