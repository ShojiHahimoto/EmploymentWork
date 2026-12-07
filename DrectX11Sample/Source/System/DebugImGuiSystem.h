#pragma once

#include "Component/TransformComponent.h"
#include "Core/World.h"
#include <Windows.h>
#include <d3d11.h>

class DebugImGuiSystem
{
public:
	/// <summary>
	/// Debug ビルド用の ImGui コンテキストと Win32 / DirectX11 バックエンドを初期化する。
	/// </summary>
	/// <param name="windowHandle">ImGui を接続する Win32 ウィンドウハンドル。</param>
	/// <param name="device">ImGui 描画に使う DirectX11 Device。</param>
	/// <param name="deviceContext">ImGui 描画に使う DirectX11 DeviceContext。</param>
	/// <returns>初期化に成功した場合は true。</returns>
	static bool Init(HWND windowHandle, ID3D11Device* device, ID3D11DeviceContext* deviceContext);
	/// <summary>
	/// ImGui の DirectX11 / Win32 バックエンドとコンテキストを破棄する。
	/// </summary>
	static void Shutdown();

	/// <summary>
	/// DebugImGuiSystem が初期化済みか確認する。
	/// </summary>
	/// <returns>初期化済みなら true。</returns>
	static bool IsInitialized();
	/// <summary>
	/// Win32 メッセージを ImGui に渡し、ゲーム側で処理を止めるべき入力か判定する。
	/// </summary>
	/// <param name="windowHandle">メッセージを受け取ったウィンドウハンドル。</param>
	/// <param name="message">Win32 メッセージ ID。</param>
	/// <param name="wParam">メッセージの追加情報。</param>
	/// <param name="lParam">メッセージの追加情報。</param>
	/// <returns>ImGui が入力を捕捉し、ゲーム側へ渡さない場合は true。</returns>
	static bool HandleWndProc(HWND windowHandle, UINT message, WPARAM wParam, LPARAM lParam);

	/// <summary>
	/// ImGui の新しいフレームを開始し、ドッキングスペースを準備する。
	/// </summary>
	static void BeginFrame();
	/// <summary>
	/// ImGui の DrawData を DirectX11 へ送って描画する。
	/// </summary>
	static void Render();

	/// <summary>
	/// 指定 TransformComponent を編集するデバッグウィンドウを描画する。
	/// </summary>
	/// <param name="windowName">ImGui ウィンドウ名。</param>
	/// <param name="transform">編集対象の TransformComponent。</param>
	static void DrawTransformEditor(const char* windowName, TransformComponent& transform);
	/// <summary>
	/// World 内の GameObject 一覧と Transform 編集、削除ボタンを表示する。
	/// </summary>
	/// <param name="world">表示・編集対象の World。</param>
	static void DrawWorldInspector(World& world);
	/// <summary>
	/// SpawnType、名前、座標、回転を指定して生成リクエストを出すデバッグウィンドウを描画する。
	/// </summary>
	/// <param name="world">生成リクエストを書き込む World。</param>
	static void DrawSpawnWindow(World& world);
	/// <summary>
	/// HitBox デバッグ描画の一括表示切り替えウィンドウを描画する。
	/// </summary>
	static void DrawHitBoxDebugWindow();
	/// <summary>
	/// SoundManager のマスター / BGM / SE 音量を調整し、設定ファイルへ保存するデバッグウィンドウを描画する。
	/// </summary>
	static void DrawSoundDebugWindow();
	/// <summary>
	/// HitBox デバッグ描画が有効か確認する。
	/// </summary>
	/// <returns>Debug ビルドで表示が有効なら true。</returns>
	static bool ShouldDrawHitBoxes();
	/// <summary>
	/// RenderTexture を ImGui ウィンドウ内に表示し、SceneView 上にマウスがあるか返す。
	/// </summary>
	/// <param name="sceneTextureView">表示する RenderTexture の ShaderResourceView。</param>
	/// <param name="textureWidth">RenderTexture の幅。</param>
	/// <param name="textureHeight">RenderTexture の高さ。</param>
	/// <returns>SceneView の画像部分がホバーされていれば true。</returns>
	static bool DrawSceneView(ID3D11ShaderResourceView* sceneTextureView, int textureWidth, int textureHeight);

private:
	static bool initialized;
	static bool drawHitBoxes;
};
