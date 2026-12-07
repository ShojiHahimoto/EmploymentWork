#pragma once

#include <SimpleMath.h>
#include <d3d11.h>
#include <wrl/client.h>
#include "Resource/TexturePreparation.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

inline constexpr char PlayerModelKey[] = "PlayerModel";

struct ModelVertex
{
	// スキニング適用前のモデル空間位置。
	DirectX::SimpleMath::Vector3 position = DirectX::SimpleMath::Vector3::Zero;
	// モデル空間での頂点法線。
	DirectX::SimpleMath::Vector3 normal = DirectX::SimpleMath::Vector3::Up;
	// 材質テクスチャを参照するUV座標。
	DirectX::SimpleMath::Vector2 uv = DirectX::SimpleMath::Vector2::Zero;

	// スキニング時に参照する最大4本のボーン番号。
	uint32_t boneIndices[4] = {};
	// 各ボーンの変形を合成する比率。未使用の要素は0。
	float boneWeights[4] = {};
};

struct ModelMesh
{
	// GPU転送用の頂点データ。
	std::vector<ModelVertex> vertices;
	// 頂点配列を参照する描画順のインデックス。
	std::vector<uint32_t> indices;
	// モデルの材質配列を参照する番号。
	uint32_t materialIndex = 0;
	// GPUに登録した頂点バッファ。
	ID3D11Buffer* vertexBuffer = nullptr;
	// GPUに登録したインデックスバッファ。
	ID3D11Buffer* indexBuffer = nullptr;

	/// <summary>
	/// ModelMesh が保持する DirectX11 Buffer を解放する。
	/// </summary>
	~ModelMesh();
	ModelMesh() = default;
	ModelMesh(const ModelMesh&) = delete;
	ModelMesh& operator=(const ModelMesh&) = delete;
	/// <summary>
	/// ModelMesh の所有する Buffer と配列をムーブする。
	/// </summary>
	/// <param name="other">ムーブ元の ModelMesh。</param>
	ModelMesh(ModelMesh&& other) noexcept;
	/// <summary>
	/// 既存 Buffer を解放し、別の ModelMesh から描画リソースをムーブ代入する。
	/// </summary>
	/// <param name="other">ムーブ元の ModelMesh。</param>
	/// <returns>ムーブ後の自分自身。</returns>
	ModelMesh& operator=(ModelMesh&& other) noexcept;
};

struct ModelMaterial
{
	// 描画側でサテン調の金属材質を選ぶ場合はtrue。
	bool satinMetal = false;
	// 読み込んだ拡散色テクスチャの素材パス。
	std::string diffuseTexturePath;
	// 拡散色をサンプルするGPUビュー。
	ID3D11ShaderResourceView* diffuseTextureView = nullptr;
	// 法線テクスチャをサンプルするGPUビュー。指定がなければ空。
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> normalTextureView;

	/// <summary>
	/// ModelMaterial が保持するテクスチャ View を解放する。
	/// </summary>
	~ModelMaterial();
	ModelMaterial() = default;
	ModelMaterial(const ModelMaterial&) = delete;
	ModelMaterial& operator=(const ModelMaterial&) = delete;
	/// <summary>
	/// ModelMaterial のテクスチャ参照をムーブする。
	/// </summary>
	/// <param name="other">ムーブ元の ModelMaterial。</param>
	ModelMaterial(ModelMaterial&& other) noexcept;
	/// <summary>
	/// 既存テクスチャ参照を解放し、別の ModelMaterial からテクスチャ参照をムーブ代入する。
	/// </summary>
	/// <param name="other">ムーブ元の ModelMaterial。</param>
	/// <returns>ムーブ後の自分自身。</returns>
	ModelMaterial& operator=(ModelMaterial&& other) noexcept;
};

struct ModelBone
{
	// モデル内でボーンを特定する名前。
	std::string name;
	// 親ボーンの配列番号。ルートの場合は-1。
	int parentIndex = -1;
	// バインド姿勢での親基準の位置。
	DirectX::SimpleMath::Vector3 bindLocalPosition = DirectX::SimpleMath::Vector3::Zero;
	// バインド姿勢での親基準の回転。
	DirectX::SimpleMath::Quaternion bindLocalRotation = DirectX::SimpleMath::Quaternion::Identity;
	// バインド姿勢での親基準の拡縮。
	DirectX::SimpleMath::Vector3 bindLocalScale = DirectX::SimpleMath::Vector3::One;
	// モデルから読み込んだバインド姿勢のローカル変換行列。
	DirectX::SimpleMath::Matrix bindLocalMatrix = DirectX::SimpleMath::Matrix::Identity;
	// 頂点を bind pose のボーン空間へ戻す行列。最終スキニング行列の作成に使う。
	DirectX::SimpleMath::Matrix offsetMatrix = DirectX::SimpleMath::Matrix::Identity;
};

struct ModelVectorKeyframe
{
	// クリップ内のキー時刻。単位はtick。
	double time = 0.0;
	// チャンネルが指定する位置または拡縮の値。
	DirectX::SimpleMath::Vector3 value = DirectX::SimpleMath::Vector3::Zero;
};

struct ModelQuaternionKeyframe
{
	// クリップ内のキー時刻。単位はtick。
	double time = 0.0;
	// キー時刻のローカル回転。
	DirectX::SimpleMath::Quaternion value = DirectX::SimpleMath::Quaternion::Identity;
};

struct ModelAnimationChannel
{
	// このトラックが対象とするボーンの名前。
	std::string boneName;
	// モデル内での対象ボーン番号。
	uint32_t boneIndex = 0;
	// 対象ボーンの位置キー。
	std::vector<ModelVectorKeyframe> positionKeys;
	// 対象ボーンの回転キー。
	std::vector<ModelQuaternionKeyframe> rotationKeys;
	// 対象ボーンの拡縮キー。
	std::vector<ModelVectorKeyframe> scaleKeys;
};

struct ModelAnimationClip
{
	// モデルに含まれるクリップの名前。
	std::string name;
	// クリップの長さ。単位はtick。
	double duration = 0.0;
	// クリップのtickを秒に換算するための1秒あたりのtick数。
	double ticksPerSecond = 0.0;
	// ボーン別のアニメーショントラック。
	std::vector<ModelAnimationChannel> channels;
};

struct PreparedModelMaterial
{
	// GPU登録後の材質へ引き継ぐサテン調の金属指定。
	bool satinMetal = false;
	// デコード元の拡散色テクスチャパス。
	std::string path;
	// CPU側でデコードした拡散色画像。
	std::shared_ptr<const TexturePreparation::Image> image;
	// CPU側でデコードした法線画像。
	std::shared_ptr<const TexturePreparation::Image> normalImage;
};

struct PreparedModelData
{
	// GPUに転送する前のメッシュ。
	std::vector<ModelMesh> meshes;
	// 床との接触計算に使うスキン付きの代表頂点。
	std::vector<ModelVertex> floorSamples;
	// デコード済み画像を含むGPU登録前の材質。
	std::vector<PreparedModelMaterial> materials;
	// メッシュから参照されるバインド姿勢の骨格。
	std::vector<ModelBone> bones;
	// モデルから読み込んだクリップ。
	std::vector<ModelAnimationClip> animationClips;
};

class ModelResource
{
public:
	~ModelResource() = default;

	/// <summary>
	/// FBX などのモデルファイルを Assimp で読み込み、メッシュ、Material、ボーン、アニメーション情報を作成する。
	/// </summary>
	/// <param name="device">描画 Buffer とテクスチャ作成に使う DirectX11 Device。</param>
	/// <param name="path">読み込むモデルファイルのパス。</param>
	/// <returns>描画可能なメッシュを 1 つ以上読み込めた場合は true。</returns>
	bool LoadFromFile(ID3D11Device* device, const std::string& path);
	/// <summary>モデルと画像をGPUに触れずに読み込む。呼び出しスレッドはCOM初期化済みとする。</summary>
	/// <param name="path">モデルのファイルパス。</param>
	/// <param name="output">読み込み結果の受け取り先。</param>
	/// <returns>有効なメッシュを読み込めた場合はtrue。</returns>
	static bool PrepareFromFile(const std::string &path, PreparedModelData &output);
	/// <summary>CPU準備済みのモデルをGPUに登録する。</summary>
	/// <param name="device">登録先のDirect3Dデバイス。</param>
	/// <param name="prepared">準備済みデータ。成功時にメッシュと骨格を移譲する。</param>
	/// <returns>描画に必要なバッファを作成できた場合はtrue。</returns>
	bool Upload(ID3D11Device *device, PreparedModelData &&prepared);
	/// <summary>
	/// ModelResource が保持する描画用 Mesh 配列を取得する。
	/// </summary>
	/// <returns>読み取り専用の Mesh 配列。</returns>
	const std::vector<ModelMesh>& GetMeshes() const;
	/// <summary>現在のスキン姿勢で床計測用の代表点の最低Y座標を求める。</summary>
	/// <param name="world">縮尺・向き・位置を適用する行列。</param>
	/// <param name="skinning">描画と同じスキン行列。静的モデルではnullptr。</param>
	/// <returns>ワールド空間での最低Y座標。代表点がない場合は原点のY座標。</returns>
	float GetLowestPointY(const DirectX::SimpleMath::Matrix& world,
		const std::vector<DirectX::SimpleMath::Matrix>* skinning) const;
	/// <summary>
	/// ModelResource が保持する Material 配列を取得する。
	/// </summary>
	/// <returns>読み取り専用の Material 配列。</returns>
	const std::vector<ModelMaterial>& GetMaterials() const;
	/// <summary>
	/// ModelResource が保持するボーン配列を取得する。
	/// </summary>
	/// <returns>読み取り専用のボーン配列。</returns>
	const std::vector<ModelBone>& GetBones() const;
	/// <summary>
	/// ModelResource が保持するアニメーションクリップ配列を取得する。
	/// </summary>
	/// <returns>読み取り専用のアニメーションクリップ配列。</returns>
	const std::vector<ModelAnimationClip>& GetAnimationClips() const;
	/// <summary>
	/// ボーン名から ModelResource 内のボーン番号を検索する。
	/// </summary>
	/// <param name="boneName">検索するボーン名。</param>
	/// <returns>見つかったボーン番号。存在しない場合は -1。</returns>
	int FindBoneIndex(const std::string& boneName) const;

private:
	// 描画用の頂点・インデックスバッファと材質参照を持つメッシュ。
	std::vector<ModelMesh> meshes;
	// 毎フレームの床接触に使う身体表面の代表頂点。
	std::vector<ModelVertex> floorSamples;
	// メッシュが番号で参照する材質とテクスチャ。
	std::vector<ModelMaterial> materials;
	// スキニングに使うボーンの階層と変換情報。
	std::vector<ModelBone> bones;
	// モデルファイルから取り込んだアニメーションクリップ。
	std::vector<ModelAnimationClip> animationClips;
};

class ModelResourceManager
{
public:
	/// <summary>
	/// 指定キーでモデルリソースを読み込み、既に読み込み済みなら再利用する。
	/// </summary>
	/// <param name="key">ResourceManager に登録するモデルキー。</param>
	/// <param name="path">読み込むモデルファイルのパス。</param>
	/// <param name="device">描画 Buffer とテクスチャ作成に使う DirectX11 Device。</param>
	/// <returns>読み込みまたは再利用に成功した場合は true。</returns>
	static bool LoadModel(const std::string& key, const std::string& path, ID3D11Device* device);
	/// <summary>
	/// 登録済みモデルリソースをキーで取得する。
	/// </summary>
	/// <param name="key">取得するモデルキー。</param>
	/// <returns>見つかった ModelResource。存在しない場合は nullptr。</returns>
	static const ModelResource* GetModel(const std::string& key);
	/// <summary>
	/// 共通プレイヤーモデルをメインスレッドから登録する。
	/// </summary>
	/// <param name="key">モデルの共有キー。</param>
	/// <param name="model">GPU登録済みのモデル。</param>
	static void RegisterPreparedPlayer(const std::string &key, std::unique_ptr<ModelResource> model);
	/// <summary>
	/// 読み込み済みのモデルリソースをすべて破棄する。
	/// </summary>
	static void UnloadAll();

private:
	// 共有キーで再利用するGPU登録済みモデル。
	static std::unordered_map<std::string, std::unique_ptr<ModelResource>> resources;
};
