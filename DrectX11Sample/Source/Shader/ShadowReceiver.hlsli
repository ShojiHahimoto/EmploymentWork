cbuffer FloorBuffer : register(b0)
{
	// ワールド座標を通常カメラのクリップ空間へ変換する。
	matrix cameraViewProjection;
	// ワールド座標を光源カメラのクリップ空間へ変換する。
	matrix lightViewProjection;
	// 床の範囲。xyが最小XZ、zwが最大XZ。
	float4 floorBounds;
	// xは深度比較用のバイアス、yは影の濃さの設定値。
	float4 shadowSettings;
};

struct ReceiverVertex
{
	// 画面上の床を描画するための位置。
	float4 position : SV_POSITION;
	// 影マップの座標と比較深度に変換する光源クリップ座標。
	float4 lightPosition : TEXCOORD0;
};
