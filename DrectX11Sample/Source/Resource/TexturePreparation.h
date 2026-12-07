#pragma once

#include <d3d11.h>

#include <cstdint>
#include <vector>

namespace TexturePreparation
{
	struct Image
	{
		// 画像の横方向のピクセル数。
		UINT width = 0;
		// 画像の縦方向のピクセル数。
		UINT height = 0;
		// GPUの読み取り形式。色空間の指定に応じてsRGB形式を使う。
		DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;
		// 行順に並ぶRGBAバイト列。1ピクセルあたり4バイト。
		std::vector<uint8_t> pixels;
	};

	/// <summary>COM初期化済みのスレッドで画像をCPUメモリへデコードする。</summary>
	/// <param name="path">画像ファイルのパス。</param>
	/// <param name="image">成功時に更新する画像データ。</param>
	/// <returns>WIC処理の結果。</returns>
	HRESULT DecodeFile(const wchar_t *path, Image &image);
	/// <summary>COM初期化済みのスレッドでメモリ上の圧縮画像をデコードする。</summary>
	/// <param name="bytes">デコード完了まで有効な入力バイト列。</param>
	/// <param name="size">入力のバイト数。</param>
	/// <param name="image">成功時に更新する画像データ。</param>
	/// <returns>WIC処理の結果。</returns>
	HRESULT DecodeMemory(const uint8_t *bytes, UINT size, Image &image);
	/// <summary>デコード済み画像から描画用テクスチャを作成する。</summary>
	/// <param name="device">登録先のDirect3Dデバイス。</param>
	/// <param name="image">CPU側のRGBA画像。</param>
	/// <param name="view">作成したビューの受け取り先。</param>
	/// <returns>Direct3D処理の結果。</returns>
	HRESULT Upload(ID3D11Device *device, const Image &image, ID3D11ShaderResourceView **view);
}
