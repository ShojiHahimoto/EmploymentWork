cbuffer TransformBuffer : register(b0)
{
	// モデル空間を現在の描画視点のクリップ空間へ変換する。
	matrix worldViewProjection;
	// モデル空間の頂点へ適用する、ボーンごとのスキニング行列。
	matrix boneMatrices[256];
	// xが非ゼロの場合にボーン変形を適用する。
	int4 skinningFlags;
	// モデル描画時に材質へ掛けるRGBA。
	float4 modelColor;
	// モデル空間を視点空間へ変換する。
	matrix worldView;
};

struct VS_INPUT
{
	// 変形前のモデル空間位置。
	float3 position : POSITION;
	// 変形前のモデル空間法線。
	float3 normal : NORMAL;
	// 材質テクスチャを参照するUV座標。
	float2 uv : TEXCOORD;
	// 変形に使う最大4本のボーン番号。
	uint4 boneIndices : BLENDINDICES;
	// ボーン番号と同じ順の合成ウェイト。
	float4 boneWeights : BLENDWEIGHT;
};

/// <summary>頂点のボーン番号とウェイトからスキニング行列を作る。</summary>
/// <param name="input">ボーン番号とウェイトを持つ頂点。</param>
/// <returns>頂点の変形に使う合成行列。</returns>
matrix GetSkinMatrix(VS_INPUT input)
{
	// ボーン番号を配列内に収め、最大4本の変形をウェイトで合成する。
	uint4 indices = min(input.boneIndices, uint4(255, 255, 255, 255));
	return boneMatrices[indices.x] * input.boneWeights.x +
		boneMatrices[indices.y] * input.boneWeights.y +
		boneMatrices[indices.z] * input.boneWeights.z +
		boneMatrices[indices.w] * input.boneWeights.w;
}
