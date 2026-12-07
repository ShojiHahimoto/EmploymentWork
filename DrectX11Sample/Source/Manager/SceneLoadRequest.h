#pragma once

#include <string>
#include <vector>
#include <functional>

class Scene;

struct PreparedSceneLoad
{
	// CPU準備の結果として追加で読み込むモーションID。
	std::vector<std::string> motionIds;
	// ワーカーの準備後、遷移先がアクティブになる前にメイン側でデータを渡す処理。
	std::function<void(Scene &)> apply;
};

struct SceneModelLoad
{
	// モデルを実行時に参照するためのリソースキー。
	std::string key;
	// 読み込むモデルファイルのパス。
	std::string path;
	// シーン間で共有するプレイヤーモデルならtrue。
	bool sharedPlayer = false;
};

struct SceneLoadRequest
{
	// ロードワーカーでCPUデータだけを準備し、シーンへの反映処理を結果として返す。
	std::function<PreparedSceneLoad()> prepareScene;
	// 遷移先で再生するBGMの識別子。
	std::string bgmId;
	// 遷移前に準備するUI画像の識別子一覧。
	std::vector<std::string> uiImageIds;
	// 遷移前に準備するエフェクト定義の識別子一覧。
	std::vector<std::string> effectIds;
	// 識別子とパスを指定するモデルのロード要求。
	std::vector<SceneModelLoad> models;
	// 遷移前に必要なテクスチャのパス一覧。
	std::vector<std::string> textures;
	// 見つかったときに読み込む、差し替え用テクスチャのパス一覧。
	std::vector<std::string> optionalTextures;
	// キャラクター本体と割り当て技を読み込むフォルダ一覧。
	std::vector<std::string> characterFolders;
	// 遷移前に準備するモーションの識別子一覧。
	std::vector<std::string> motionIds;
};
