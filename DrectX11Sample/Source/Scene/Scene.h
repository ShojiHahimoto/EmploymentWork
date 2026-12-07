#pragma once

#include "Resource/ModelResource.h"
#include "Data/CharacterData.h"
#include "Data/MotionData.h"
#include "Data/EffectData.h"
#include <wrl/client.h>

class Renderer;
class World;
class SceneManager;
class LoadWorker;
class SaveWorker;
struct SceneLoadRequest;

class Scene
{
public:
	/// <summary>派生シーンを基底型から破棄できるようにする。</summary>
	virtual ~Scene() = default;

	/// <summary>新しくアクティブになったシーンを初期化する。</summary>
	virtual void Enter() = 0;
	/// <summary>遷移前に必要な素材とデータを登録する。</summary>
	/// <param name="request">追加するロード要求の格納先。基底実装は既存値を維持する。</param>
	virtual void DescribeLoad(SceneLoadRequest &request) const;
	/// <summary>アクティブなシーンを終了し、終了時の処理を行う。</summary>
	virtual void Exit() = 0;

	/// <summary>シーンのコントローラーやシステムを所定の順で更新する。</summary>
	virtual void Update() = 0;
	/// <summary>現在のシーンを描画する。</summary>
	/// <param name="renderer">描画先のレンダラー。</param>
	virtual void Draw(Renderer& renderer) = 0;
	/// <summary>画面サイズの変更をシーンに通知する。</summary>
	/// <param name="width">画面幅。単位はピクセル。</param>
	/// <param name="height">画面高さ。単位はピクセル。</param>
	virtual void OnResize(int width, int height) = 0;

	/// <summary>シーンが所有するWorldを取得する。</summary>
	/// <returns>更新可能なWorldへの参照。</returns>
	virtual World& GetWorld() = 0;
	/// <summary>シーンが所有するWorldを参照する。</summary>
	/// <returns>読み取り専用のWorldへの参照。</returns>
	virtual const World& GetWorld() const = 0;
	/// <summary>シーンが所有するGPU画像を検索する。</summary>
	/// <param name="path">ロード要求に指定した画像パス。</param>
	/// <returns>シーンが所有するビューへの借用ポインタ。未登録ならnullptr。</returns>
	ID3D11ShaderResourceView *FindSceneTexture(const std::string &path) const;

protected:
	// 管理側から借りるCPUロード用ワーカー。
	LoadWorker *loadWorker = nullptr;
	// 管理側から借りる保存用ワーカー。
	SaveWorker *saveWorker = nullptr;
	/// <summary>シーンに登録済みのキャラクターデータを取得する。</summary>
	/// <param name="folder">ロード要求に指定したキャラクターフォルダ。</param>
	/// <returns>準備済みデータ。未登録ならnullptr。</returns>
	std::shared_ptr<const CharacterData> FindSceneCharacter(const std::string &folder) const;
	/// <summary>シーンが所有するモデルを検索する。</summary>
	/// <param name="key">ロード要求に指定したモデルキー。</param>
	/// <returns>シーンが所有するモデルへの借用ポインタ。未登録ならnullptr。</returns>
	const ModelResource *FindSceneModel(const std::string &key) const;

private:
	friend class SceneManager;
	friend class ModelResourceManager;
	friend class MotionDataManager;
	friend class EffectDataManager;
	// エフェクトIDで参照する、シーンの準備済みエフェクト定義。
	std::unordered_map<std::string, EffectData> sceneEffects;
	// モーションIDで参照する、シーン所有の再生データ。
	std::unordered_map<std::string, std::unique_ptr<MotionData>> sceneMotions;
	// ロードに指定したフォルダで参照するキャラクターデータ。
	std::unordered_map<std::string, std::shared_ptr<const CharacterData>> sceneCharacters;
	// ロード時に指定したモデルキーで参照する、シーン所有のモデル。
	std::unordered_map<std::string, std::unique_ptr<ModelResource>> sceneModels;
	// ロード時に指定した画像パスで参照する、シーン所有のGPUビュー。
	std::unordered_map<std::string, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> sceneTextures;
};
