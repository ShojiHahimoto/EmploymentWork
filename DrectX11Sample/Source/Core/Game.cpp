#include "Core/Game.h"
#include "Manager/SceneManager.h"
#include "Manager/FadeManager.h"
#include "Scene/TitleScene.h"
#include "Scene/BattleScene.h"
#include "Input/InputSystem.h"
#include "Core/Application.h"
#include "System/DebugImGuiSystem.h"
#include "Manager/SoundManager.h"
#include "Core/Debugger.h"

#include <memory>
#include "Input/UIInputSystem.h"
#include "UI/UIRenderer.h"

void Game::Init()
{
	rendererInitialized = SUCCEEDED(renderer.Init());
	if (!rendererInitialized)
	{
		return;
	}

	// 描画デバイスを共有するデバッグUIと、ゲーム共通の入力・専用UIを初期化する。
	DebugImGuiSystem::Init(
		Application::GetWindow(),
		Renderer::GetDevice(),
		Renderer::GetDeviceContext());

	Input::InputSystem::Initialize();
	GameUI::UIInputSystem::Reset();
	if (!GameUI::UIRenderer::Initialize(Renderer::GetDevice(), static_cast<int>(Application::GetWidth()),
									   static_cast<int>(Application::GetHeight())))
	{
		DebugLog("[UI] Dedicated UI renderer initialization failed.");
	}

	// ワーカーを起動し、音量設定とシーンの素材読み込みを依頼できるようにする。
	SceneManager& sceneManager = SceneManager::GetInstance();
	loadWorker.Start();
	saveWorker.Start();
	SoundManager::GetInstance().Initialize(loadWorker, saveWorker);
	sceneManager.Initialize(loadWorker, saveWorker, static_cast<int>(Application::GetWidth()),
							static_cast<int>(Application::GetHeight()));
	// 起動時の遷移先としてタイトルを予約する。
	sceneManager.RequestChangeScene(
		std::make_unique<TitleScene>(
			static_cast<int>(Application::GetWidth()),
			static_cast<int>(Application::GetHeight())));
}

void Game::Update()
{
	// 先に入力を確定し、今フレームのシーン更新が同じ入力結果を参照できるようにする。
	Input::InputSystem::Update();
	GameUI::UIInputSystem::Update(Application::GetWindow());

	// シーン更新後に遷移要求を反映し、そのフレームの音声も更新する。
	SceneManager& sceneManager = SceneManager::GetInstance();
	sceneManager.Update();
	sceneManager.ApplyPendingSceneChange();
	SoundManager::GetInstance().Update();
}

void Game::Draw()
{
	if (!rendererInitialized)
	{
		return;
	}

	// シーンを描画し、ロード中でなければデバッグ用の音声調整を追加する。
	renderer.DrawStart();
	DebugImGuiSystem::BeginFrame();
	SceneManager::GetInstance().Draw(renderer);
	if (!SceneManager::GetInstance().IsLoading())
	{
		DebugImGuiSystem::DrawSoundDebugWindow();
	}
	// ロード画面にはフェードを重ねず、インジケーターを見える状態に保つ。
	if (!SceneManager::GetInstance().IsShowingLoadingScreen())
	{
		FadeManager::GetInstance().Draw(
			static_cast<int>(Application::GetWidth()), static_cast<int>(Application::GetHeight()));
	}
	DebugImGuiSystem::Render();
	renderer.DrawEnd();
}

void Game::OnResize(int width, int height)
{
	if (!rendererInitialized || width <= 0 || height <= 0)
	{
		return;
	}

	// GPU側の描画先の更新が成功してから、各描画利用先に寸法を渡す。
	if (FAILED(Renderer::ResizeWindow(width, height)))
	{
		rendererInitialized = false;
		return;
	}

	SceneManager::GetInstance().OnResize(width, height);
	GameUI::UIRenderer::Resize(width, height);
}

void Game::Uninit()
{
	// 非同期処理を停止してから、シーンおよびワーカーの結果を使う機能を解放する。
	loadWorker.Stop();
	saveWorker.Stop();
	SceneManager::GetInstance().Shutdown();
	Input::InputSystem::Shutdown();
	SoundManager::GetInstance().Shutdown();
	DebugImGuiSystem::Shutdown();
	GameUI::UIInputSystem::Reset();
	GameUI::UIRenderer::Shutdown();
	rendererInitialized = false;

	// 最後に、各画面が使っていた描画デバイスを解放する。
	renderer.Uninit();
}
