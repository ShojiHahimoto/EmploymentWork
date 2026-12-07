#pragma once

#define _CRT_SECURE_NO_WARNINGS

#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <SimpleMath.h>
#include <SpriteBatch.h>
#include <io.h>
#include <locale.h>
#include <memory>
#include <string>
#include <string_view>
#include <span>
#include <vector>

#pragma comment(lib, "directxtk.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

#define SAFE_RELEASE(p){ if(p){ p->Release(); p = nullptr; } }

struct VETREX_3D
{
	DirectX::SimpleMath::Vector3 position;
	DirectX::SimpleMath::Vector3 normal;
	DirectX::SimpleMath::Color color;
	DirectX::SimpleMath::Vector2 uv;
};

enum EBlendState
{
	BS_NONE = 0,
	BS_ALPHABLEND,
	BS_ADDITIVE,
	BS_SUBTRACTION,
	MAX_BLENDSTATE
};

struct LineVertex
{
	DirectX::SimpleMath::Vector3 position;
	DirectX::SimpleMath::Vector3 color;
};

struct DebugCubeVertex
{
	DirectX::SimpleMath::Vector3 position;
	DirectX::SimpleMath::Color color;
};

struct DebugBoxVertex
{
	DirectX::SimpleMath::Vector3 position;
};

class ModelResource;

class Renderer
{
public:
	static constexpr int MaxModelSkinningBoneCount = 256;

	struct RenderTexture
	{
		// 描画結果を保持するカラー画像。
		ID3D11Texture2D* texture = nullptr;
		// カラー画像を描画先として使うビュー。
		ID3D11RenderTargetView* renderTargetView = nullptr;
		// この描画先専用の深度・ステンシルビュー。
		ID3D11DepthStencilView* depthStencilView = nullptr;
		// 描画結果を後続のシェーダーで読むためのビュー。
		ID3D11ShaderResourceView* shaderResourceView = nullptr;
		// 描画先の幅。単位はピクセル。
		int width = 0;
		// 描画先の高さ。単位はピクセル。
		int height = 0;
	};

	struct ScreenRectDraw
	{
		// クライアント領域の描画先と、その矩形へ適用する色。
		RECT destination = {};
		DirectX::SimpleMath::Color color = DirectX::SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f);
	};

	/// <summary>本体ウィンドウの矩形へ描画し、終了時に描画領域・カメラ・出力状態を戻す。</summary>
	class ScopedRenderRegion
	{
	public:
		/// <summary>既存の描画領域と出力状態を退避して、専用 viewport / scissor を設定する。</summary>
		/// <param name="region">バックバッファ上のプレビュー矩形。
		/// クライアント座標での描画領域。</param>
		/// <param name="preserveBackground">trueなら先に描いたUI背景を青色で塗り直さず保持する。</param>
		/// <remarks>指定矩形をプレビュー描画先にする。バックバッファ内の有効矩形を渡す。</remarks>
		ScopedRenderRegion(const RECT& region, bool preserveBackground = false);
		~ScopedRenderRegion();
		ScopedRenderRegion(const ScopedRenderRegion&) = delete;
		ScopedRenderRegion& operator=(const ScopedRenderRegion&) = delete;
	private:
		// 領域切り替え前に有効だったビューポート。
		D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
		// 領域切り替え前に有効だった切り抜き矩形。
		RECT scissors[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
		// 終了時に復元するビューポートの個数。
		UINT viewportCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
		// 終了時に復元する切り抜き矩形の個数。
		UINT scissorCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
		// 領域切り替え前のラスタライズ状態。
		ID3D11RasterizerState* rasterizer = nullptr;
		// 領域切り替え前の深度・ステンシル状態。
		ID3D11DepthStencilState* depth = nullptr;
		// 領域切り替え前の色合成状態。
		ID3D11BlendState* blend = nullptr;
		// 領域切り替え前のカラー出力先。
		ID3D11RenderTargetView* target = nullptr;
		// 領域切り替え前の深度出力先。
		ID3D11DepthStencilView* depthTarget = nullptr;
		// 深度・ステンシル状態と一緒に戻す比較参照値。
		UINT stencilRef = 0;
		// 色合成状態と一緒に戻すサンプルマスク。
		UINT sampleMask = 0;
		// 色合成状態と一緒に戻すRGBAの係数。
		float blendFactor[4] = {};
		// 領域切り替え前の視点変換。
		DirectX::SimpleMath::Matrix view;
		// 領域切り替え前の投影変換。
		DirectX::SimpleMath::Matrix projection;
	};

private:
	struct DebugCubeConstantBuffer
	{
		// モデル座標から現在の描画視点のクリップ座標への変換。
		DirectX::SimpleMath::Matrix worldViewProjection;
	};

	struct DebugBoxConstantBuffer
	{
		// モデル座標から現在の描画視点のクリップ座標への変換。
		DirectX::SimpleMath::Matrix worldViewProjection;
		DirectX::SimpleMath::Color color;
	};

	struct ModelConstantBuffer
	{
		// モデル座標から現在の描画視点のクリップ座標への変換。
		DirectX::SimpleMath::Matrix worldViewProjection;
		// 頂点シェーダーへ転送するボーンごとの変形行列。
		DirectX::SimpleMath::Matrix boneMatrices[MaxModelSkinningBoneCount];
		// xで頂点シェーダーのボーン変形を有効にする。
		DirectX::XMINT4 skinningFlags;
		// モデルの材質へ掛けるRGBA。
		DirectX::SimpleMath::Color modelColor;
		// モデル座標から視点座標への変換。
		DirectX::SimpleMath::Matrix worldView;
	};

	// 作成された描画デバイスの機能レベル。
	static D3D_FEATURE_LEVEL m_FeatureLevel;

	// GPUリソース作成に使うDirect3Dデバイス。
	static ID3D11Device* m_pDevice;
	// 描画命令と描画状態を設定するコンテキスト。
	static ID3D11DeviceContext* m_pDeviceContext;
	// バックバッファの取得と画面提示に使うスワップチェーン。
	static IDXGISwapChain* m_pSwapChain;
	// ウィンドウのバックバッファを描画先として扱うビュー。
	static ID3D11RenderTargetView* m_pRenderTargetView;
	// ウィンドウ描画で使う深度・ステンシルビュー。
	static ID3D11DepthStencilView* m_pDepthStencilView;
	// 終了時に対応するCOM終了処理が必要ならtrue。
	static bool m_ComInitialized;

	static ID3D11Buffer* m_pWorldBuffer;
	static ID3D11Buffer* m_pViewBuffer;
	static ID3D11Buffer* m_pProjectionBuffer;
	static ID3D11Buffer* m_pTextureBuffer;

	static ID3D11DepthStencilState* m_pDepthStateEnable;
	static ID3D11DepthStencilState* m_pDepthStateDisable;

	static ID3D11BlendState* m_BlendState[MAX_BLENDSTATE];
	static ID3D11BlendState* m_pBlendStateATC;

	static ID3D11RasterizerState* m_pRasterizerSolid;
	static ID3D11RasterizerState* m_pRasterizerPreview;
	static ID3D11RasterizerState* m_pRasterizerWireframe;

	// カメラは Renderer が所有しない。外部から渡された行列だけを保持する。
	static DirectX::SimpleMath::Matrix m_ViewMatrix;
	static DirectX::SimpleMath::Matrix m_ProjectionMatrix;

	// カメラ確認用の最小 3D 描画リソース。
	static ID3D11VertexShader* m_pDebugCubeVertexShader;
	static ID3D11PixelShader* m_pDebugCubePixelShader;
	static ID3D11InputLayout* m_pDebugCubeInputLayout;
	static ID3D11Buffer* m_pDebugCubeVertexBuffer;
	static ID3D11Buffer* m_pDebugCubeIndexBuffer;
	static ID3D11Buffer* m_pDebugCubeConstantBuffer;

	// Debug ビルドの PushBox / HurtBox / AttackBox 表示用の単色透明 AABB 描画リソース。
	static ID3D11VertexShader* m_pDebugBoxVertexShader;
	static ID3D11PixelShader* m_pDebugBoxPixelShader;
	static ID3D11InputLayout* m_pDebugBoxInputLayout;
	static ID3D11Buffer* m_pDebugBoxVertexBuffer;
	static ID3D11Buffer* m_pDebugBoxIndexBuffer;
	static ID3D11Buffer* m_pDebugBoxConstantBuffer;

	// モデル描画用リソース。頂点のボーン番号とウェイトを使い、GPUで姿勢変形する。
	static ID3D11VertexShader* m_pModelVertexShader;
	static ID3D11PixelShader* m_pModelPixelShader;
	static ID3D11InputLayout* m_pModelInputLayout;
	static ID3D11Buffer* m_pModelConstantBuffer;
	static ID3D11SamplerState* m_pModelSamplerState;
	static ID3D11ShaderResourceView* m_pWhiteTextureView;
	static std::unique_ptr<DirectX::SpriteBatch> m_pSpriteBatch;

	/// <summary>
	/// バックバッファの RenderTargetView と DepthStencilView を作成する。
	/// </summary>
	/// <param name="width">作成する深度バッファの幅。</param>
	/// <param name="height">作成する深度バッファの高さ。</param>
	/// <returns>作成結果の HRESULT。</returns>
	static HRESULT CreateRenderAndDepthResources(int width, int height);
	/// <summary>
	/// DirectX11 の Viewport を指定サイズに設定する。
	/// </summary>
	/// <param name="width">Viewport の幅。</param>
	/// <param name="height">Viewport の高さ。</param>
	static void SetViewport(int width, int height);

	/// <summary>
	/// デバッグキューブ描画に必要な Buffer、Shader、InputLayout を作成する。
	/// </summary>
	/// <returns>作成結果の HRESULT。</returns>
	static HRESULT CreateDebugCubeResources();
	/// <summary>
	/// HitBox デバッグ描画に必要な単色 AABB 用 Buffer、Shader、InputLayout を作成する。
	/// </summary>
	/// <returns>作成結果の HRESULT。</returns>
	static HRESULT CreateDebugBoxResources();
	/// <summary>
	/// モデル描画に必要な Shader、InputLayout、ConstantBuffer、Sampler を作成する。
	/// </summary>
	/// <returns>作成結果の HRESULT。</returns>
	static HRESULT CreateModelRenderResources();
	/// <summary>シャドウマップと床描画に必要なDirect3Dリソースを作る。</summary>
	/// <returns>生成またはシェーダーコンパイルの結果。</returns>
	static HRESULT CreateShadowResources();
	/// <summary>シャドウマップと床描画用のGPUリソースを解放する。</summary>
	static void ReleaseShadowResources();
	/// <summary>描画済みの床にシャドウマップの影だけを合成する。</summary>
	/// <param name="minX">床の左端。</param>
	/// <param name="maxX">床の右端。</param>
	/// <param name="nearZ">床の手前端。</param>
	/// <param name="farZ">床の奥端。</param>
	static void DrawShadowFloor(float minX, float maxX, float nearZ, float farZ);
	/// <summary>通常描画と深度描画で同じモデル定数を作る。</summary>
	/// <param name="worldViewProjection">対象視点のモデル変換行列。</param>
	/// <param name="color">モデルに掛ける色。</param>
	/// <param name="skinningMatrices">同じフレームのボーン行列。なしなら静的モデル。</param>
	/// <returns>GPUへ送る定数バッファの内容。</returns>
	static ModelConstantBuffer BuildModelConstants(const DirectX::SimpleMath::Matrix &worldViewProjection,
		const DirectX::SimpleMath::Color &color, const std::vector<DirectX::SimpleMath::Matrix> *skinningMatrices);
	/// <summary>
	/// テクスチャ未設定 Material 用の 1x1 白テクスチャを作成する。
	/// </summary>
	/// <returns>作成結果の HRESULT。</returns>
	static HRESULT CreateWhiteTextureResource();
	/// <summary>
	/// 文字列で埋め込まれた HLSL ソースをコンパイルする。
	/// </summary>
	/// <param name="source">HLSL ソース文字列。</param>
	/// <param name="entryPoint">コンパイルするエントリポイント名。</param>
	/// <param name="target">vs_5_0 などのコンパイルターゲット。</param>
	/// <param name="blob">コンパイル結果の受け取り先。</param>
	/// <returns>コンパイル結果の HRESULT。</returns>
	static HRESULT CompileShader(const char* source, const char* entryPoint, const char* target, ID3DBlob** blob);
	/// <summary>
	/// 外部 HLSL ファイルをコンパイルする。
	/// </summary>
	/// <param name="path">読み込む HLSL ファイルパス。</param>
	/// <param name="entryPoint">コンパイルするエントリポイント名。</param>
	/// <param name="target">vs_5_0 などのコンパイルターゲット。</param>
	/// <param name="blob">コンパイル結果の受け取り先。</param>
	/// <returns>コンパイル結果の HRESULT。</returns>
	static HRESULT CompileShaderFromFile(const std::wstring& path, const char* entryPoint, const char* target, ID3DBlob** blob);
	/// <summary>
	/// バトル背景として、白ベースのトレーニングルーム風グリッド空間を描画する。
	/// </summary>
	/// <param name="stageMinX">ロジック上の左画面端 X。</param>
	/// <param name="stageMaxX">ロジック上の右画面端 X。</param>
	/// <param name="nearZ">床の手前端。</param>
	/// <param name="farZ">床の奥端。</param>
	/// <param name="wallHeight">壁の高さ。</param>
	/// <param name="gridStep">グリッドの間隔。</param>
	/// <param name="receiveShadows">現在のシャドウマップを床に適用する場合はtrue。</param>
	/// <summary>共有の部屋素材と面描画用GPUリソースを起動時に作る。</summary>
	/// <returns>リソースの初期化結果。</returns>
	static HRESULT CreateTrainingRoomResources();
	/// <summary>共有の部屋素材と面描画用GPUリソースを解放する。</summary>
	static void ReleaseTrainingRoomResources();
	/// <summary>部屋の６面を拡散照明で描き、床だけに鏡面反射を加算する。</summary>
	/// <param name="minX">左端。</param>
	/// <param name="maxX">右端。</param>
	/// <param name="nearZ">手前端。</param>
	/// <param name="farZ">奥端。</param>
	/// <param name="height">天井の高さ。</param>
	/// <returns>６面を描画した場合はtrue。</returns>
	static bool DrawTrainingRoomSurfaces(float minX, float maxX, float nearZ, float farZ, float height);
	/// <summary>
	/// デバッグキューブ描画用の DirectX11 リソースを解放する。
	/// </summary>
	static void ReleaseDebugCubeResources();
	/// <summary>
	/// HitBox デバッグ描画用の DirectX11 リソースを解放する。
	/// </summary>
	static void ReleaseDebugBoxResources();
	/// <summary>
	/// モデル描画用の DirectX11 リソースを解放する。
	/// </summary>
	static void ReleaseModelRenderResources();

public:
	/// <summary>
	/// DirectX11 の Device、SwapChain、描画リソースを初期化する。
	/// </summary>
	/// <returns>初期化結果の HRESULT。</returns>
	static HRESULT Init();
	/// <summary>
	/// Renderer が保持する DirectX11 リソースをすべて解放する。
	/// </summary>
	static void Uninit();
	/// <summary>
	/// バックバッファ描画を開始し、既定のクリア色と深度で画面を初期化する。
	/// </summary>
	static void DrawStart();
	/// <summary>
	/// バックバッファの描画内容を SwapChain で表示する。
	/// </summary>
	static void DrawEnd();
	/// <summary>
	/// ゲーム本体とプレビューで共通して使う既定背景色を取得する。
	/// </summary>
	/// <returns>既定のクリア色。</returns>
	static DirectX::SimpleMath::Color GetDefaultClearColor();

	/// <summary>
	/// Renderer が保持している DirectX11 Device を取得する。
	/// </summary>
	/// <returns>DirectX11 Device ポインタ。</returns>
	static ID3D11Device* GetDevice();
	/// <summary>
	/// Renderer が保持している DirectX11 DeviceContext を取得する。
	/// </summary>
	/// <returns>DirectX11 DeviceContext ポインタ。</returns>
	static ID3D11DeviceContext* GetDeviceContext();

	/// <summary>
	/// ウィンドウサイズ変更に合わせて SwapChain と深度リソースを作り直す。
	/// </summary>
	/// <param name="width">新しい幅。</param>
	/// <param name="height">新しい高さ。</param>
	/// <returns>リサイズ結果の HRESULT。</returns>
	static HRESULT ResizeWindow(int width, int height);
	/// <summary>
	/// SceneView などに使うオフスクリーン描画用 RenderTexture を作成する。
	/// </summary>
	/// <param name="renderTexture">作成結果を書き込む RenderTexture。</param>
	/// <param name="width">RenderTexture の幅。</param>
	/// <param name="height">RenderTexture の高さ。</param>
	/// <returns>作成結果の HRESULT。</returns>
	static HRESULT CreateRenderTexture(RenderTexture& renderTexture, int width, int height);
	/// <summary>
	/// RenderTexture が保持する DirectX11 リソースを解放する。
	/// </summary>
	/// <param name="renderTexture">解放対象の RenderTexture。</param>
	static void ReleaseRenderTexture(RenderTexture& renderTexture);
	/// <summary>
	/// 指定 RenderTexture を描画先に設定し、指定色でクリアする。
	/// </summary>
	/// <param name="renderTexture">描画先にする RenderTexture。</param>
	/// <param name="clearColor">RenderTexture のクリア色。</param>
	static void BeginRenderTexture(RenderTexture& renderTexture, const float clearColor[4]);
	/// <summary>
	/// 描画先をメインのバックバッファへ戻す。
	/// </summary>
	static void RestoreBackBuffer();

	/// <summary>
	/// 以降の描画で使う View 行列と Projection 行列を設定する。
	/// </summary>
	/// <param name="view">カメラの View 行列。</param>
	/// <param name="projection">カメラの Projection 行列。</param>
	static void SetViewProjection(
		const DirectX::SimpleMath::Matrix& view,
		const DirectX::SimpleMath::Matrix& projection);

	/// <summary>
	/// 指定 World 行列でデバッグキューブを描画する。
	/// </summary>
	/// <param name="world">キューブの World 行列。</param>
	static void DrawDebugCube(const DirectX::SimpleMath::Matrix& world);
	/// <summary>
	/// 指定 World 行列と色で、HitBox デバッグ用の透明 AABB を描画する。
	/// </summary>
	/// <param name="world">AABB の World 行列。</param>
	/// <param name="color">描画色。alpha で透過度を指定する。</param>
	static void DrawDebugBox(const DirectX::SimpleMath::Matrix& world, const DirectX::SimpleMath::Color& color);

	static void DrawTrainingRoomBackground(float stageMinX, float stageMaxX,
		float nearZ = -30.0f, float farZ = 56.0f, float wallHeight = 48.0f, float gridStep = 5.0f,
		bool receiveShadows = false);
	struct ShadowCaster
	{
		const ModelResource *model = nullptr;
		DirectX::SimpleMath::Matrix world;
		const std::vector<DirectX::SimpleMath::Matrix> *skinningMatrices = nullptr;
	};
	/// <summary>光源視点からモデルの深度を記録し、元の描画先と出力状態を復元する。</summary>
	/// <param name="casters">通常描画と同じワールド・ボーン行列を持つモデル一覧。</param>
	/// <param name="center">光源カメラの注視点。</param>
	/// <param name="coverage">正射影範囲の一辺の長さ。</param>
	static void DrawShadowMap(std::span<const ShadowCaster> casters, const DirectX::SimpleMath::Vector3 &center,
		float coverage);
	struct ModelAlbedoOverride
	{
		std::string_view sourceFilename;
		ID3D11ShaderResourceView* texture = nullptr;
	};
	/// <summary>
	/// ModelResource の各 Mesh を、Material テクスチャ付きで描画する。
	/// </summary>
	/// <param name="model">描画するモデルリソース。</param>
	/// <param name="world">モデルの World 行列。</param>
	/// <param name="skinningMatrices">GPU スキニングに使うボーン行列配列。nullptr の場合は静的モデルとして描画する。</param>
	/// <returns>1 つ以上の Mesh を描画できた場合は true。</returns>
	static bool DrawModel(
		const ModelResource& model,
		const DirectX::SimpleMath::Matrix& world,
		const std::vector<DirectX::SimpleMath::Matrix>* skinningMatrices = nullptr);
	/// <summary>
	/// ModelResource の各 Mesh を、指定色を乗算しながら描画する。
	/// </summary>
	/// <param name="model">描画するモデルリソース。</param>
	/// <param name="world">モデルの World 行列。</param>
	/// <param name="color">モデル色。alpha が 1 未満なら半透明合成する。</param>
	/// <param name="disableDepth">true の場合、比較用ゴーストなどとして深度を無効化して描画する。</param>
	/// <param name="skinningMatrices">GPU スキニングに使うボーン行列配列。nullptr の場合は静的モデルとして描画する。</param>
	/// <param name="albedoOverride">現在の描画だけで差し替える拡散テクスチャ。</param>
	/// <returns>1 つ以上の Mesh を描画できた場合は true。</returns>
	static bool DrawModel(
		const ModelResource& model,
		const DirectX::SimpleMath::Matrix& world,
		const DirectX::SimpleMath::Color& color,
		bool disableDepth,
		const std::vector<DirectX::SimpleMath::Matrix>* skinningMatrices = nullptr,
		const ModelAlbedoOverride* albedoOverride = nullptr);
	/// <summary>
	/// WIC 対応画像ファイルを DirectX11 の ShaderResourceView として読み込む。
	/// </summary>
	/// <param name="path">読み込む画像ファイルパス。</param>
	/// <param name="textureView">読み込み結果の ShaderResourceView 受け取り先。</param>
	/// <returns>読み込み結果の HRESULT。</returns>
	static HRESULT LoadTextureFromFile(const std::string& path, ID3D11ShaderResourceView** textureView);
	/// <summary>
	/// Renderer 経由で読み込んだ ShaderResourceView を解放する。
	/// </summary>
	/// <param name="textureView">解放する ShaderResourceView。</param>
	static void ReleaseTexture(ID3D11ShaderResourceView*& textureView);
	/// <summary>
	/// Texture2D の ShaderResourceView から元画像サイズを取得する。
	/// </summary>
	/// <param name="textureView">サイズを取得する ShaderResourceView。</param>
	/// <param name="width">取得した幅の書き込み先。</param>
	/// <param name="height">取得した高さの書き込み先。</param>
	/// <returns>Texture2D のサイズを取得できた場合は true。</returns>
	static bool GetTextureSize(ID3D11ShaderResourceView* textureView, int& width, int& height);
	/// <summary>
	/// 画面座標の 2D 矩形を単色で描画する。
	/// </summary>
	/// <param name="destination">描画先の画面座標 RECT。</param>
	/// <param name="color">矩形色。alpha で透過度を指定する。</param>
	static void DrawScreenRect(const RECT& destination, const DirectX::SimpleMath::Color& color);
	/// <summary>UI などの単色矩形を 1 回の SpriteBatch でまとめて描画する。</summary>
	/// <param name="draws">画面座標と色の描画要求。</param>
	/// <remarks>単色矩形の配列を 1 回の SpriteBatch で描画する。</remarks>
	static void DrawScreenRectBatch(const std::vector<ScreenRectDraw>& draws);
	/// <summary>
	/// テクスチャの指定領域を画面座標の 2D 矩形へ描画する。
	/// </summary>
	/// <param name="textureView">描画する ShaderResourceView。</param>
	/// <param name="destination">描画先の画面座標 RECT。</param>
	/// <param name="source">切り出すテクスチャ領域。</param>
	/// <param name="color">乗算する描画色。</param>
	/// <param name="flipX">左右を反転して描く場合はtrue。</param>
	static void DrawTextureRegion(ID3D11ShaderResourceView* textureView, const RECT& destination, const RECT& source, const DirectX::SimpleMath::Color& color, bool flipX = false);
	/// <summary>
	/// 指定テクスチャをバックバッファ全体に描画する。
	/// </summary>
	/// <param name="textureView">描画する ShaderResourceView。</param>
	/// <param name="width">描画先の幅。</param>
	/// <param name="height">描画先の高さ。</param>
	static void DrawFullscreenTexture(ID3D11ShaderResourceView* textureView, int width, int height);
	/// <summary>
	/// 深度テストの有効・無効を切り替える。
	/// </summary>
	/// <param name="Enable">深度テストを有効にするなら true。</param>
	static void SetDepthEnable(bool Enable);
};
