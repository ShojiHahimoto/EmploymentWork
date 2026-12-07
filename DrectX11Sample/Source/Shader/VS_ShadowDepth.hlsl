#include "ModelSkinning.hlsli"

/// <summary>モデルの姿勢を影マップ用の描画座標へ変換する。</summary>
/// <param name="input">位置とボーン情報を持つ頂点。</param>
/// <returns>光源視点のクリップ座標。</returns>
float4 VSMain(VS_INPUT input) : SV_POSITION
{
	// モデルと同じ骨格変形をかけ、影マップ用の座標に投影する。
	float4 position = float4(input.position, 1.0f);
	if (skinningFlags.x != 0)
	{
		position = mul(position, GetSkinMatrix(input));
	}

	return mul(position, worldViewProjection);
}
