#include "Manager/SceneManager.h"

#include "Manager/FadeManager.h"
#include "Core/Debugger.h"
#include "Core/Renderer.h"
#include "Data/CharacterDataLoader.h"
#include "Data/MotionDataLoader.h"
#include "Data/EffectDataLoader.h"

#include <algorithm>
#include <chrono>
#include <exception>
#include <cmath>
#include <numbers>

namespace
{
	constexpr int SceneFadeFrames = 18;
	constexpr int LoadingDotCount = 10;
}

SceneManager& SceneManager::GetInstance()
{
	static SceneManager instance;
	return instance;
}

void SceneManager::Initialize(LoadWorker &worker, SaveWorker &writer, int width, int height)
{
	loadWorker = &worker;
	saveWorker = &writer;
	this->width = width;
	this->height = height;
}

void SceneManager::RequestChangeScene(std::unique_ptr<Scene> nextScene)
{
	if (!nextScene || pendingScene || !loadWorker)
	{
		return;
	}

	pendingScene = std::move(nextScene);
	transition = Transition::FadeOut;
	auto& fade = FadeManager::GetInstance();
	fade.Start(fade.GetOpacity(), 1, currentScene ? SceneFadeFrames : 0);
}

void SceneManager::BeginLoading()
{
	loadingStarted = true;

	// 遷移先から必要素材を集め、使用できないUI画像と準備済みの共有モデルを外す。
	SceneLoadRequest request;
	pendingScene->DescribeLoad(request);
	if (!GameUI::UIRenderer::IsInitialized())
	{
		request.uiImageIds.clear();
	}
	std::erase_if(request.models, [](const SceneModelLoad &model)
	{
		return model.sharedPlayer && ModelResourceManager::GetModel(model.key);
	});

	pendingBgmId = request.bgmId;

	// 準備対象がある場合だけ遷移優先度でワーカーへ渡し、完了を取得できるようにする。
	if (!request.bgmId.empty() || !request.models.empty() || !request.textures.empty() || !request.optionalTextures.empty() || !request.characterFolders.empty() ||
		!request.motionIds.empty() || request.prepareScene || !request.uiImageIds.empty() || !request.effectIds.empty())
	{
		using PreparationTask = std::packaged_task<std::optional<PreparedAssets>()>;
		auto prepare = std::make_shared<PreparationTask>([request = std::move(request)]
		{
			return PrepareAssets(request);
		});
		preparedAssets = prepare->get_future();
		loadWorker->Submit(std::packaged_task<void()>([prepare]
		{
			(*prepare)();
		}), LoadPriority::SceneTransition);
	}
}

std::optional<SceneManager::PreparedAssets> SceneManager::PrepareAssets(const SceneLoadRequest &request)
{
	PreparedAssets result;
	if (!request.bgmId.empty())
	{
		result.bgm = SoundManager::PrepareSound(request.bgmId);
	}

	if (!request.uiImageIds.empty())
	{
		result.uiImages = GameUI::UIRenderer::PrepareAssets("assets/texture/UI/Parts/assets.json", request.uiImageIds);
		if (result.uiImages.empty())
		{
			return std::nullopt;
		}
	}

	// モデルをCPU側で読み込み、必須モデルを準備できなければ遷移用の結果を返さない。
	for (const auto &model : request.models)
	{
		PreparedModelData data;
		if (!ModelResource::PrepareFromFile(model.path, data) &&
			!ModelResource::PrepareFromFile("DrectX11Sample/" + model.path, data))
		{
			DebugLog("[Loading] Model preparation failed: ", model.path);

			return std::nullopt;
		}

		result.models.emplace_back(model, std::move(data));
	}

	// 必須画像を起点に、任意画像とエミッターが参照する画像を重複なく集める。
	auto texturePaths = request.textures;
	for (const auto& path : request.optionalTextures)
	{
		if (std::find(texturePaths.begin(), texturePaths.end(), path) == texturePaths.end())
		{
			texturePaths.push_back(path);
		}
	}
	for (const auto &id : request.effectIds)
	{
		EffectData effect;
		if (!EffectDataLoader::LoadEffectData(id, effect))
		{
			continue;
		}

		for (const auto &emitter : effect.emitters)
		{
			if (!emitter.texturePath.empty() &&
				std::find(texturePaths.begin(), texturePaths.end(), emitter.texturePath) == texturePaths.end())
			{
				texturePaths.push_back(emitter.texturePath);
			}
		}

		result.effects.emplace(id, std::move(effect));
	}

	// 画像をデコードし、必須画像の失敗だけを準備全体の失敗として扱う。
	for (const auto &path : texturePaths)
	{
		TexturePreparation::Image image;
		const std::wstring widePath(path.begin(), path.end());
		if (FAILED(TexturePreparation::DecodeFile(widePath.c_str(), image)) &&
			FAILED(TexturePreparation::DecodeFile((L"DrectX11Sample/" + widePath).c_str(), image)))
		{
			DebugLog("[Loading] Texture preparation failed: ", path);

			if (std::find(request.textures.begin(), request.textures.end(), path) != request.textures.end())
			{
				return std::nullopt;
			}

			continue;
		}

		result.textures.emplace_back(path, std::move(image));
	}

	// 同じフォルダは一度だけ読み込み、欠落がある場合も取得済みの項目を保持する。
	for (const auto &folder : request.characterFolders)
	{
		if (result.characters.contains(folder))
		{
			continue;
		}

		auto character = std::make_shared<CharacterData>();
		if (!CharacterDataLoader::LoadCharacterData(folder, *character))
		{
			DebugLog("[Loading] Character preparation incomplete; using defaults for missing data: ", folder);
		}

		result.characters.emplace(folder, std::move(character));
	}

	const auto prepareMotion = [&result](const std::string &id)
	{
		if (id.empty() || result.motions.contains(id))
		{
			return;
		}

		auto motion = std::make_unique<MotionData>();
		if (!MotionDataLoader::LoadMotionData(id, *motion))
		{
			// 欠落を記録して、技の初回再生で同じファイルを再探索しない。
			motion.reset();
		}

		result.motions.emplace(id, std::move(motion));
	};

	// 明示されたモーションに加え、キャラクターの割り当て技が使うモーションを先読みする。
	for (const auto &id : request.motionIds)
	{
		prepareMotion(id);
	}

	for (const auto &[folder, character] : result.characters)
	{
		for (const auto &assigned : character->attacks)
		{
			prepareMotion(assigned.attack.motionDataId);
		}
	}

	if (request.prepareScene)
	{
		// シーン固有の準備で追加されたモーションも読み、結果の反映はメイン側に渡す。
		auto prepared = request.prepareScene();
		for (const auto &id : prepared.motionIds)
		{
			prepareMotion(id);
		}

		result.applySceneData = std::move(prepared.apply);
	}

	return result;
}

bool SceneManager::PublishAssets(PreparedAssets &&assets)
{
	// メイン側でモデルをGPUに登録し、共用モデルとシーン専用モデルを振り分ける。
	auto *device = Renderer::GetDevice();
	std::vector<std::pair<std::string, std::unique_ptr<ModelResource>>> sharedPlayers;

	for (auto &[request, data] : assets.models)
	{
		auto model = std::make_unique<ModelResource>();
		if (!model->Upload(device, std::move(data)))
		{
			return false;
		}

		if (request.sharedPlayer)
		{
			sharedPlayers.emplace_back(request.key, std::move(model));
		}
		else
		{
			pendingScene->sceneModels.emplace(request.key, std::move(model));
		}
	}

	// デコード済み画像からシェーダー用ビューを作り、遷移先のパス参照へ登録する。
	for (const auto &[path, image] : assets.textures)
	{
		Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view;
		if (FAILED(TexturePreparation::Upload(device, image, view.GetAddressOf())))
		{
			return false;
		}

		pendingScene->sceneTextures.emplace(path, std::move(view));
	}

	for (auto &[key, model] : sharedPlayers)
	{
		ModelResourceManager::RegisterPreparedPlayer(key, std::move(model));
	}

	// 読み込み済み定義を引き渡してから、シーン固有のデータを反映する。
	pendingScene->sceneCharacters = std::move(assets.characters);
	pendingScene->sceneMotions = std::move(assets.motions);
	pendingScene->sceneEffects = std::move(assets.effects);
	if (assets.applySceneData)
	{
		assets.applySceneData(*pendingScene);
	}

	if (!GameUI::UIRenderer::UploadAssets(assets.uiImages))
	{
		return false;
	}

	// BGMを再生可能に登録する。登録できない場合もシーン遷移は続行する。
	if (!pendingBgmId.empty() &&
		!SoundManager::GetInstance().RegisterSound(pendingBgmId, std::move(assets.bgm), true, true))
	{
		DebugLog("[Sound] Scene BGM unavailable: ", pendingBgmId);
	}

	return true;
}

void SceneManager::ApplyPendingSceneChange()
{
	// 黒いロード画面が一度描画されてから、予約済みの遷移を進める。
	if (transition != Transition::Loading || !pendingScene || !loadingDrawn)
	{
		return;
	}

	if (!loadingStarted)
	{
		BeginLoading();
	}

	// 素材の準備を待つ間はこのフレームを抜け、完了したらメイン側へ登録する。
	const bool loadHadAssets = preparedAssets.valid();
	if (loadHadAssets)
	{
		if (preparedAssets.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
		{
			return;
		}

		bool published = false;
		try
		{
			auto assets = preparedAssets.get();
			published = assets && PublishAssets(std::move(*assets));
		}
		catch (const std::exception &error)
		{
			DebugLog("[Loading] ", error.what());
		}

		if (!published)
		{
			// 遷移先を破棄し、旧シーンのBGMと画面を復帰させる。
			DebugLog("[Loading] Scene transition canceled.");
			pendingScene.reset();
			pendingBgmId.clear();
			SoundManager::GetInstance().PlayBGM(currentBgmId);
			BeginFadeIn();

			return;
		}
	}

	if (!loadHadAssets)
	{
		GameUI::UIRenderer::UnloadAssets();
	}

	// 遷移元の終了処理を済ませてから、新しいシーンへ所有権を移す。
	if (currentScene)
	{
		currentScene->Exit();
		currentScene.reset();
	}

	currentScene = std::move(pendingScene);
	currentBgmId = std::move(pendingBgmId);
	currentScene->loadWorker = loadWorker;
	currentScene->saveWorker = saveWorker;

	// 最新サイズでシーンを初期化し、BGMを再生してからフェードインする。
	currentScene->OnResize(width, height);
	currentScene->Enter();
	SoundManager::GetInstance().PlayBGM(currentBgmId);
	BeginFadeIn();
}

void SceneManager::BeginFadeIn()
{
	transition = Transition::FadeIn;
	FadeManager::GetInstance().Start(1, 0, SceneFadeFrames);
}

Scene* SceneManager::GetCurrentScene()
{
	return currentScene.get();
}

const Scene* SceneManager::GetCurrentScene() const
{
	return currentScene.get();
}

bool SceneManager::HasScene() const
{
	return currentScene != nullptr;
}

void SceneManager::Update()
{
	auto& fade = FadeManager::GetInstance();
	fade.Update();

	switch (transition)
	{
	case Transition::FadeOut:
		// 完全に暗転してからロード表示に切り替え、ロード中は無音にする。
		if (fade.IsFinished())
		{
			transition = Transition::Loading;
			loadingDrawn = false;
			loadingStarted = false;
			loadingFrame = 0;
			SoundManager::GetInstance().StopBGM();
		}
		break;
	case Transition::Loading:
		loadingFrame = (loadingFrame + 1) % (LoadingDotCount * 5);
		break;
	case Transition::FadeIn:
		// フェードイン中も新シーンは通常どおり更新し、演出終了時に遷移状態だけを解除する。
		if (fade.IsFinished())
		{
			transition = Transition::None;
		}
		[[fallthrough]];
	case Transition::None:
		if (currentScene)
		{
			currentScene->Update();
		}
		break;
	}
}

void SceneManager::Draw(Renderer& renderer)
{
	if (transition == Transition::Loading)
	{
		DrawLoadingScreen(renderer);
		loadingDrawn = true;

		return;
	}

	if (currentScene)
	{
		currentScene->Draw(renderer);
	}
}

void SceneManager::DrawLoadingScreen(Renderer& renderer) const
{
	using DirectX::SimpleMath::Color;
	constexpr int radius = 4;
	std::vector<Renderer::ScreenRectDraw> shapes;
	shapes.reserve(1 + LoadingDotCount * (radius * 2 + 1));
	shapes.push_back({{0, 0, width, height}, Color(0, 0, 0, 1)});

	const int centerX = width - 48;
	const int centerY = height - 44;
	const int head = loadingFrame / 5;
	for (int index = 0; index < LoadingDotCount; ++index)
	{
		const float angle = 2.0f * std::numbers::pi_v<float> * index / LoadingDotCount;
		const int x = centerX + static_cast<int>(std::sin(angle) * 22.0f);
		const int y = centerY - static_cast<int>(std::cos(angle) * 22.0f);
		const int age = (head - index + LoadingDotCount) % LoadingDotCount;
		const float brightness = 1.0f - 0.09f * age;
		for (int row = -radius; row <= radius; ++row)
		{
			const int half = static_cast<int>(std::sqrt(radius * radius - row * row));
			shapes.push_back({{x - half, y + row, x + half + 1, y + row + 1},
				Color(brightness, brightness, brightness, 1)});
		}
	}

	Renderer::DrawScreenRectBatch(shapes);

	GameUI::DrawCommand label;
	label.type = GameUI::DrawCommandType::Text;
	label.bounds = {centerX - 162, centerY - 20, centerX - 34, centerY + 20};
	label.text = L"\u30ed\u30fc\u30c9\u4e2d";
	label.color = Color(1, 1, 1, 1);
	label.fontSize = 22.0f;
	label.horizontalAlignment = GameUI::TextHorizontalAlignment::Far;
	GameUI::UIRenderer::Draw(renderer, {label});
}

void SceneManager::OnResize(int width, int height)
{
	this->width = width;
	this->height = height;

	if (currentScene)
	{
		currentScene->OnResize(width, height);
	}

	if (pendingScene)
	{
		pendingScene->OnResize(width, height);
	}
}

void SceneManager::Shutdown()
{
	loadWorker = nullptr;
	saveWorker = nullptr;
	preparedAssets = {};
	pendingScene.reset();
	transition = Transition::None;
	FadeManager::GetInstance().Start(0, 0, 0);

	if (currentScene)
	{
		currentScene->Exit();
		currentScene.reset();
	}
}

bool SceneManager::IsLoading() const
{
	return transition != Transition::None;
}

bool SceneManager::IsShowingLoadingScreen() const
{
	return transition == Transition::Loading;
}
