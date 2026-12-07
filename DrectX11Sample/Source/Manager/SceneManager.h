#pragma once

#include "Scene/Scene.h"
#include "Manager/LoadWorker.h"
#include "Manager/SaveWorker.h"
#include "Manager/SceneLoadRequest.h"
#include "Manager/SoundManager.h"
#include "UI/UIRenderer.h"
#include <memory>
#include <optional>

class SceneManager
{
public:
	/// <summary>
	/// SceneManager の唯一のインスタンスを取得する。
	/// </summary>
	/// <returns>SceneManager の参照。</returns>
	static SceneManager& GetInstance();
	/// <summary>ロード・保存ワーカーと画面サイズを登録する。</summary>
	/// <param name="worker">Game が起動・停止を管理するロードワーカー。</param>
	/// <param name="writer">Game が起動・停止を管理する保存専用ワーカー。</param>
	/// <param name="width">初期画面幅。</param>
	/// <param name="height">初期画面高さ。</param>
	void Initialize(LoadWorker &worker, SaveWorker &writer, int width, int height);

	/// <summary>
	/// 次のシーンを予約し、暗転を開始する。
	/// </summary>
	/// <param name="nextScene">次に有効化する Scene。</param>
	void RequestChangeScene(std::unique_ptr<Scene> nextScene);
	/// <summary>
	/// 予約されている Scene 切り替えを適用し、旧 Scene の終了処理と新 Scene の開始処理を行う。
	/// </summary>
	void ApplyPendingSceneChange();

	/// <summary>
	/// 現在有効な Scene を取得する。
	/// </summary>
	/// <returns>現在の Scene。存在しない場合は nullptr。</returns>
	Scene* GetCurrentScene();
	/// <summary>
	/// 現在有効な Scene を読み取り専用で取得する。
	/// </summary>
	/// <returns>現在の Scene。存在しない場合は nullptr。</returns>
	const Scene* GetCurrentScene() const;
	/// <summary>
	/// 現在有効な Scene が存在するか確認する。
	/// </summary>
	/// <returns>Scene が存在すれば true。</returns>
	bool HasScene() const;

	/// <summary>フェードを一度進め、暗転とロードが済んだらシーンの更新を再開する。</summary>
	void Update();
	/// <summary>
	/// 現在の Scene の描画処理を呼び出す。
	/// </summary>
	/// <param name="renderer">Scene 描画に使う Renderer。</param>
	void Draw(Renderer& renderer);
	/// <summary>
	/// ウィンドウサイズ変更を現在の Scene に通知する。
	/// </summary>
	/// <param name="width">新しい幅。</param>
	/// <param name="height">新しい高さ。</param>
	void OnResize(int width, int height);
	/// <summary>
	/// 予約 Scene と現在 Scene を破棄し、現在 Scene があれば終了処理を呼ぶ。
	/// </summary>
	void Shutdown();
	/// <summary>遷移先の準備または切り替えを待っているか確認する。</summary>
	/// <returns>遷移が予約中ならtrue。</returns>
	bool IsLoading() const;
	/// <summary>黒いロード画面を表示中か確認する。</summary>
	/// <returns>ロード中の表示を描いている場合はtrue。</returns>
	bool IsShowingLoadingScreen() const;

private:
	SceneManager() = default;
	~SceneManager() = default;

	SceneManager(const SceneManager&) = delete;
	SceneManager& operator=(const SceneManager&) = delete;

	// 更新・描画中のシーン。切り替えが成功するまで保持する。
	std::unique_ptr<Scene> currentScene;
	// ロード完了後に現在のシーンへ昇格する遷移先。
	std::unique_ptr<Scene> pendingScene;
	// 現在のシーンのBGM。遷移失敗時の再開にも使う。
	std::string currentBgmId;
	// 遷移先で開始するBGMのID。
	std::string pendingBgmId;

	/// <summary>
	/// 準備した素材をここに格納する
	/// </summary>
	struct PreparedAssets
	{
		// UIレンダラーへ登録するデコード済み画像。
		GameUI::UIRenderer::PreparedImages uiImages;
		// 遷移先で再生するBGMの準備結果。
		SoundManager::PreparedSound bgm;
		// 遷移先のWorldで参照するエフェクト定義。
		std::unordered_map<std::string, EffectData> effects;
		// 登録先の指定を伴う、GPU転送前のモデルデータ。
		std::vector<std::pair<SceneModelLoad, PreparedModelData>> models;
		// 素材パスをキーに登録する、GPU転送前の画像。
		std::vector<std::pair<std::string, TexturePreparation::Image>> textures;
		// フォルダごとに読み込んだキャラクター定義。
		std::unordered_map<std::string, std::shared_ptr<const CharacterData>> characters;
		// モーションIDごとの定義。欠落したIDはnullptrで保持する。
		std::unordered_map<std::string, std::unique_ptr<MotionData>> motions;
		// メイン側で遷移先に固有の準備結果を反映する処理。
		std::function<void(Scene &)> applySceneData;
	};

	// 次のシーンのCPU側素材を準備するワーカー。
	LoadWorker *loadWorker = nullptr;
	// シーンに引き渡す保存用ワーカー。
	SaveWorker *saveWorker = nullptr;
	// 非同期準備の結果。必須素材を準備できなければ結果は空。
	std::future<std::optional<PreparedAssets>> preparedAssets;
	enum class Transition { None, FadeOut, Loading, FadeIn };
	// 更新・描画を切り替える現在の遷移段階。
	Transition transition = Transition::None;
	// ロード画面のインジケーターを進めるフレーム番号。
	int loadingFrame = 0;

	/// <summary>暗転後にロード画面へ切り替え、素材を非同期で準備する。</summary>
	void BeginLoading();
	/// <summary>ロード画面を閉じ、現在のシーンを黒から表示する。</summary>
	void BeginFadeIn();
	/// <summary>黒背景にロード中の文字と時計回りのインジケーターを描画する。</summary>
	/// <param name="renderer">文字の描画に使うレンダラー。</param>
	void DrawLoadingScreen(Renderer& renderer) const;
	// 遷移先へ引き継ぐ最新のクライアント幅。
	int width = 0;
	// 遷移先へ引き継ぐ最新のクライアント高さ。
	int height = 0;
	// ロード画面を少なくとも一度描画した場合はtrue。
	bool loadingDrawn = false;
	// 今回の遷移でロード開始処理を呼んだ場合はtrue。
	bool loadingStarted = false;

	/// <summary>モデルと画像をGPUやシーンに触れずに読み込む。</summary>
	/// <param name="request">次のシーンに必要な素材一覧。</param>
	/// <returns>準備済みの素材。必須素材の読み込み失敗時は空。</returns>
	static std::optional<PreparedAssets> PrepareAssets(const SceneLoadRequest &request);
	/// <summary>準備済み素材をGPU登録し、次のシーンまたは共通モデルキャッシュへ渡す。</summary>
	/// <param name="assets">ワーカーから受け取ったCPUデータ。</param>
	/// <returns>必須素材のGPU登録に成功した場合はtrue。</returns>
	bool PublishAssets(PreparedAssets &&assets);
};
