#include "System/DebugImGuiSystem.h"

#include "Component/CameraComponent.h"
#include "Component/CharacterAttackDataComponent.h"
#include "Component/CharacterParameterComponent.h"
#include "Component/HitBoxComponent.h"
#include "Component/HealthComponent.h"
#include "Component/InputHistoryComponent.h"
#include "Component/StateComponent.h"
#include "Component/VelocityComponent.h"
#include "Core/Debugger.h"
#include "Core/Application.h"
#include "Manager/SoundManager.h"
#include "System/TransformSystem.h"

#include <cstdint>
#include <chrono>
#include <filesystem>

#include "ThirdParty/imgui-docking/imgui.h"
#include "ThirdParty/imgui-docking/backends/imgui_impl_dx11.h"
#include "ThirdParty/imgui-docking/backends/imgui_impl_win32.h"
#include "ThirdParty/ImGuizmo/ImGuizmo.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
	HWND windowHandle,
	UINT message,
	WPARAM wParam,
	LPARAM lParam);

using namespace DirectX::SimpleMath;

bool DebugImGuiSystem::initialized = false;
bool DebugImGuiSystem::drawHitBoxes = false;

#if defined(_DEBUG)
namespace
{
	constexpr const char* JapaneseFontPath = "assets/font/static/NotoSansJP-Regular.ttf";
	constexpr float DebugImGuiFontSize = 18.0f;

	// 描画フレーム間の実時間だけを計測する。固定60fpsのゲーム更新には使用しない。
	using FpsClock = std::chrono::steady_clock;
	FpsClock::time_point fpsSampleStart;
	unsigned int renderedFrameIntervals = 0;
	double measuredFps = 0.0;
	bool fpsSampleStarted = false;
	bool fpsSampleReady = false;
	constexpr double FpsSampleSeconds = 0.5;

	/// <summary>
	/// 描画間隔を実時間で集計し、全シーン共通のFPSウィンドウを表示する。
	/// </summary>
	void DrawFpsWindow()
	{
		const auto now = FpsClock::now();
		if (!fpsSampleStarted)
		{
			fpsSampleStart = now;
			fpsSampleStarted = true;
		}
		else
		{
			// BeginFrame は Game::Draw ごとに一度だけ呼ばれるため、
			// 更新の追いつき処理を数えず、描画・待機・更新に費やした実時間を含められる。
			++renderedFrameIntervals;
			const double elapsedSeconds = std::chrono::duration<double>(now - fpsSampleStart).count();
			if (elapsedSeconds >= FpsSampleSeconds)
			{
				measuredFps = renderedFrameIntervals / elapsedSeconds;
				fpsSampleReady = true;
				renderedFrameIntervals = 0;
				fpsSampleStart = now;
			}
		}

		// 閉じるボタンを設けず、シーン遷移後も常に確認できるようにする。
		if (ImGui::Begin("FPS", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse))
		{
			if (fpsSampleReady)
			{
				ImGui::Text("FPS: %.1f", measuredFps);
			}
			else
			{
				ImGui::TextUnformatted("FPS: --");
			}
		}
		ImGui::End();
	}

	/// <summary>
	/// ImGui に日本語グリフを含むフォントを登録し、UTF-8 の日本語文字列を表示できるようにする。
	/// </summary>
	/// <param name="io">フォントを登録する ImGuiIO。</param>
	void LoadJapaneseFont(ImGuiIO& io)
	{
		if (!std::filesystem::exists(JapaneseFontPath))
		{
			DebugLog("[DebugImGui] Japanese font not found. Path=", JapaneseFontPath);
			io.Fonts->AddFontDefault();
			return;
		}

		ImFont* japaneseFont = io.Fonts->AddFontFromFileTTF(
			JapaneseFontPath,
			DebugImGuiFontSize,
			nullptr,
			io.Fonts->GetGlyphRangesJapanese());
		if (!japaneseFont)
		{
			DebugLog("[DebugImGui] Japanese font load failed. Path=", JapaneseFontPath);
			io.Fonts->AddFontDefault();
			return;
		}

		io.FontDefault = japaneseFont;
	}
}
#endif

bool DebugImGuiSystem::Init(HWND windowHandle, ID3D11Device* device, ID3D11DeviceContext* deviceContext)
{
	if (initialized)
	{
		return true;
	}

	if (!windowHandle || !device || !deviceContext)
	{
		return false;
	}

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	ImGuiIO& io = ImGui::GetIO();
#if defined(_DEBUG)
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
	LoadJapaneseFont(io);

	ImGui::StyleColorsDark();

	// Viewport を有効にすると ImGui ウィンドウをアプリ外へ分離できる。
	ImGuiStyle& style = ImGui::GetStyle();
	if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	{
		style.WindowRounding = 0.0f;
		style.Colors[ImGuiCol_WindowBg].w = 1.0f;
	}
#else
	// 製品版ではギズモとプレビューの描画だけに使い、ウィンドウ設定は保存しない。
	io.IniFilename = nullptr;
#endif

	if (!ImGui_ImplWin32_Init(windowHandle))
	{
		ImGui::DestroyContext();
		return false;
	}

	if (!ImGui_ImplDX11_Init(device, deviceContext))
	{
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
		return false;
	}

#if defined(_DEBUG)
	fpsSampleStarted = false;
	fpsSampleReady = false;
	renderedFrameIntervals = 0;
	measuredFps = 0.0;
#endif
	initialized = true;
	return true;
}

void DebugImGuiSystem::Shutdown()
{
	if (!initialized)
	{
		return;
	}

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
	initialized = false;
}

bool DebugImGuiSystem::IsInitialized()
{
	return initialized;
}

bool DebugImGuiSystem::HandleWndProc(HWND windowHandle, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (!initialized)
	{
		return false;
	}

	const bool handledByImGui = ImGui_ImplWin32_WndProcHandler(windowHandle, message, wParam, lParam) != 0;
	// このbackendはWM_IME_COMPOSITIONを内部でDefWindowProcWへ渡す。
	// 専用UIへ入力中も、Application側で同じメッセージを再処理してはならない。
	if (message == WM_IME_COMPOSITION)
	{
		return true;
	}
#if defined(_DEBUG)
	if (!handledByImGui)
	{
		return false;
	}

	// 終了、リサイズ、アクティブ状態の変化はアプリ本体にも必ず通す。
	// ImGui が入力状態を更新しても、ここで飲み込むと Game 側の管理が止まる。
	switch (message)
	{
	case WM_CLOSE:
	case WM_DESTROY:
	case WM_SIZE:
	case WM_ACTIVATE:
	case WM_ENTERSIZEMOVE:
	case WM_EXITSIZEMOVE:
		return false;
	default:
		break;
	}

	const ImGuiIO& io = ImGui::GetIO();
	switch (message)
	{
	case WM_MOUSEMOVE:
	case WM_NCMOUSEMOVE:
	case WM_MOUSELEAVE:
	case WM_NCMOUSELEAVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
	case WM_XBUTTONDOWN:
	case WM_XBUTTONUP:
	case WM_MOUSEWHEEL:
	case WM_MOUSEHWHEEL:
		return io.WantCaptureMouse;

	case WM_KEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYDOWN:
	case WM_SYSKEYUP:
	case WM_CHAR:
		// 全角入力は ImGui backend が IME 確定文字を処理する。
		// ここで通すと Application 側の DefWindowProcW でも処理され、同じ文字が二重入力されることがある。
	case WM_IME_COMPOSITION:
	case WM_IME_CHAR:
		return io.WantCaptureKeyboard;

	default:
		return false;
	}
#else
	// ギズモ用に入力を記録した後、専用UIにも同じ入力を渡す。
	(void)handledByImGui;
	return false;
#endif
}

void DebugImGuiSystem::BeginFrame()
{
	if (!initialized)
	{
		return;
	}

#if defined(_DEBUG)
	auto &io = ImGui::GetIO();
	if (Application::IsFullscreen())
	{
		io.ConfigFlags &= ~ImGuiConfigFlags_ViewportsEnable;
	}
	else
	{
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
	}
#endif

	// エディターのギズモとプレビュー用に描画フレームを開始する。
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	ImGuizmo::BeginFrame();

#if defined(_DEBUG)
	// 中央領域を透過して、ゲーム画面を ImGui の背景で覆わないようにする。
	// デバッグウィンドウだけをドッキング・分離できる状態に保つ。
	ImGui::DockSpaceOverViewport(
		0,
		nullptr,
		ImGuiDockNodeFlags_PassthruCentralNode);
	DrawFpsWindow();
#endif
}

void DebugImGuiSystem::Render()
{
	if (!initialized)
	{
		return;
	}

	// ギズモを含む描画リストをゲーム画面に重ねる。
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

#if defined(_DEBUG)
	const ImGuiIO& io = ImGui::GetIO();
	// The next frame checks this even when viewports have just been re-enabled.
	ImGui::UpdatePlatformWindows();
	if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
	{
		ImGui::RenderPlatformWindowsDefault();
	}
#endif
}

void DebugImGuiSystem::DrawTransformEditor(const char* windowName, TransformComponent& transform)
{
#if defined(_DEBUG)
	if (!initialized)
	{
		return;
	}

	ImGui::SetNextWindowPos(ImVec2(20.0f, 20.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(320.0f, 150.0f), ImGuiCond_FirstUseEver);

	if (ImGui::Begin(windowName))
	{
		Vector3 position = TransformSystem::GetLocalPosition(transform);
		Vector3 rotation = TransformSystem::GetLocalEulerRotationDegrees(transform);
		Vector3 scale = TransformSystem::GetLocalScale(transform);

		if (ImGui::DragFloat3("Position", &position.x, 0.05f))
		{
			TransformSystem::SetLocalPosition(transform, position);
		}

		if (ImGui::DragFloat3("Rotation", &rotation.x, 0.5f))
		{
			TransformSystem::SetLocalEulerRotationDegrees(transform, rotation);
		}

		if (ImGui::DragFloat3("Scale", &scale.x, 0.01f, 0.001f, 100.0f))
		{
			TransformSystem::SetLocalScale(transform, scale);
		}

		if (ImGui::Button("Reset"))
		{
			TransformSystem::SetLocalPosition(transform, Vector3::Zero);
			TransformSystem::SetLocalEulerRotationDegrees(transform, Vector3::Zero);
			TransformSystem::SetLocalScale(transform, Vector3::One);
		}
	}

	ImGui::End();
#else
	(void)windowName;
	(void)transform;
#endif
}

void DebugImGuiSystem::DrawWorldInspector(World& world)
{
#if defined(_DEBUG)
	if (!initialized)
	{
		return;
	}

	ImGui::SetNextWindowPos(ImVec2(20.0f, 190.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(420.0f, 420.0f), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("World Objects"))
	{
		for (GameObject& object : world.GetGameObjects())
		{
			ImGui::PushID(static_cast<int>(object.id));

			const bool isActiveCamera = object.id == world.GetActiveCameraId();
			const char* objectName = object.name.empty() ? "GameObject" : object.name.c_str();
			char label[128] = {};
			sprintf_s(label, "%s (ID: %u)%s", objectName, object.id, isActiveCamera ? " [Active Camera]" : "");

			if (ImGui::TreeNode(label))
			{
				ImGui::Text("Components:");
				if (world.HasComponent<TransformComponent>(object.id)) ImGui::BulletText("Transform");
				if (world.HasComponent<CameraComponent>(object.id)) ImGui::BulletText("Camera");
				if (world.HasComponent<VelocityComponent>(object.id)) ImGui::BulletText("Velocity");
				if (world.HasComponent<StateComponent>(object.id)) ImGui::BulletText("State");
				if (world.HasComponent<InputHistoryComponent>(object.id)) ImGui::BulletText("InputHistory");
				if (world.HasComponent<CharacterParameterComponent>(object.id)) ImGui::BulletText("CharacterParameter");
				if (world.HasComponent<CharacterAttackDataComponent>(object.id)) ImGui::BulletText("CharacterAttackData");
				if (world.HasComponent<HitBoxComponent>(object.id)) ImGui::BulletText("HitBox");
				if (const HealthComponent* health = world.GetComponent<HealthComponent>(object.id))
				{
					ImGui::BulletText("Health: %d / %d", health->currentHp, health->maxHp);
				}

				HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(object.id);
				if (hitBox && ImGui::TreeNode("HitBox Settings"))
				{
					ImGui::Checkbox("PushBox Enabled", &hitBox->pushBox.enabled);
					ImGui::DragFloat2("PushBox Position Offset X / Y", &hitBox->pushBox.offset.x, 0.01f);
					ImGui::DragFloat2("PushBox Width / Height", &hitBox->pushBox.size.x, 0.01f, 0.0f, 10.0f);
					ImGui::Separator();
					ImGui::Checkbox("HurtBox Enabled", &hitBox->hurtBox.enabled);
					ImGui::DragFloat2("HurtBox Position Offset X / Y", &hitBox->hurtBox.offset.x, 0.01f);
					ImGui::DragFloat2("HurtBox Width / Height", &hitBox->hurtBox.size.x, 0.01f, 0.0f, 10.0f);
					ImGui::TreePop();
				}

				TransformComponent* transform = world.GetTransform(object.id);
				if (transform)
				{
					Vector3 position = TransformSystem::GetLocalPosition(*transform);
					Vector3 rotation = TransformSystem::GetLocalEulerRotationDegrees(*transform);
					Vector3 scale = TransformSystem::GetLocalScale(*transform);

					if (ImGui::DragFloat3("Position", &position.x, 0.05f))
					{
						TransformSystem::SetLocalPosition(*transform, position);
					}

					if (ImGui::DragFloat3("Rotation", &rotation.x, 0.5f))
					{
						TransformSystem::SetLocalEulerRotationDegrees(*transform, rotation);
					}

					if (ImGui::DragFloat3("Scale", &scale.x, 0.01f, 0.001f, 100.0f))
					{
						TransformSystem::SetLocalScale(*transform, scale);
					}
				}

				if (isActiveCamera)
				{
					ImGui::BeginDisabled();
					ImGui::Button("Delete");
					ImGui::EndDisabled();
				}
				else if (ImGui::Button("Delete"))
				{
					world.RequestDestroy(object.id);
				}

				ImGui::TreePop();
			}

			ImGui::PopID();
		}
	}

	ImGui::End();
#else
	(void)world;
#endif
}

void DebugImGuiSystem::DrawSpawnWindow(World& world)
{
#if defined(_DEBUG)
	if (!initialized)
	{
		return;
	}

	static int selectedType = 0;
	static char objectName[64] = "DebugCube";
	static Vector3 position = Vector3(0.0f, 0.0f, 6.0f);
	static Vector3 rotation = Vector3::Zero;

	ImGui::SetNextWindowPos(ImVec2(460.0f, 20.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(320.0f, 160.0f), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Debug Spawn"))
	{
		struct SpawnTypeOption
		{
			const char* label;
			SpawnType type;
		};

		static constexpr SpawnTypeOption spawnTypeOptions[] =
		{
			{ "DebugCube", SpawnType::DebugCube },
			{ "Debugman", SpawnType::Debugman },
			{ "DebugPlayer", SpawnType::DebugPlayer },
			{ "DebugPlayer2", SpawnType::DebugPlayer2 },
		};

		const char* spawnTypeLabels[IM_ARRAYSIZE(spawnTypeOptions)] = {};
		for (int i = 0; i < IM_ARRAYSIZE(spawnTypeOptions); ++i)
		{
			spawnTypeLabels[i] = spawnTypeOptions[i].label;
		}

		if (selectedType < 0 || selectedType >= IM_ARRAYSIZE(spawnTypeOptions))
		{
			selectedType = 0;
		}

		ImGui::Combo("Type", &selectedType, spawnTypeLabels, IM_ARRAYSIZE(spawnTypeLabels));
		ImGui::InputText("Name", objectName, IM_ARRAYSIZE(objectName));
		ImGui::DragFloat3("Position", &position.x, 0.05f);
		ImGui::DragFloat3("Rotation", &rotation.x, 0.5f);

		if (ImGui::Button("Spawn"))
		{
			world.RequestSpawn(spawnTypeOptions[selectedType].type, objectName, position, rotation);
		}
	}

	ImGui::End();
#else
	(void)world;
#endif
}

void DebugImGuiSystem::DrawHitBoxDebugWindow()
{
#if defined(_DEBUG)
	if (!initialized)
	{
		return;
	}

	ImGui::SetNextWindowPos(ImVec2(460.0f, 190.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(300.0f, 150.0f), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("HitBox Debug"))
	{
		ImGui::Checkbox("Show HitBoxes", &drawHitBoxes);
		ImGui::Separator();
		ImGui::Text("PushBox");
		ImGui::SameLine();
		ImGui::ColorButton("PushBoxColor", ImVec4(1.0f, 1.0f, 1.0f, 0.28f), ImGuiColorEditFlags_NoTooltip);
		ImGui::Text("HurtBox");
		ImGui::SameLine();
		ImGui::ColorButton("HurtBoxColor", ImVec4(0.0f, 1.0f, 0.2f, 0.28f), ImGuiColorEditFlags_NoTooltip);
		ImGui::Text("Invincible HurtBox");
		ImGui::SameLine();
		ImGui::ColorButton("InvincibleHurtBoxColor", ImVec4(1.0f, 0.9f, 0.0f, 0.30f), ImGuiColorEditFlags_NoTooltip);
		ImGui::Text("AttackBox");
		ImGui::SameLine();
		ImGui::ColorButton("AttackBoxColor", ImVec4(1.0f, 0.0f, 0.0f, 0.32f), ImGuiColorEditFlags_NoTooltip);
	}

	ImGui::End();
#endif
}

void DebugImGuiSystem::DrawSoundDebugWindow()
{
#if defined(_DEBUG)
	if (!initialized)
	{
		return;
	}

	SoundManager& soundManager = SoundManager::GetInstance();
	float masterVolume = soundManager.GetMasterVolume();
	float bgmVolume = soundManager.GetBGMVolume();
	float seVolume = soundManager.GetSEVolume();

	ImGui::SetNextWindowPos(ImVec2(460.0f, 360.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(320.0f, 160.0f), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Sound Settings"))
	{
		if (ImGui::SliderFloat("Master Volume", &masterVolume, 0.0f, 1.0f))
		{
			soundManager.SetMasterVolume(masterVolume);
		}
		if (ImGui::SliderFloat("BGM Volume", &bgmVolume, 0.0f, 1.0f))
		{
			soundManager.SetBGMVolume(bgmVolume);
		}
		if (ImGui::SliderFloat("SE Volume", &seVolume, 0.0f, 1.0f))
		{
			soundManager.SetSEVolume(seVolume);
		}

		if (ImGui::Button("Save"))
		{
			soundManager.SaveAudioSettings();
		}
		ImGui::SameLine();
		if (ImGui::Button("Reload"))
		{
			soundManager.LoadAudioSettings();
		}
	}

	ImGui::End();
#endif
}

bool DebugImGuiSystem::ShouldDrawHitBoxes()
{
#if defined(_DEBUG)
	return initialized && drawHitBoxes;
#else
	return false;
#endif
}

bool DebugImGuiSystem::DrawSceneView(ID3D11ShaderResourceView* sceneTextureView, int textureWidth, int textureHeight)
{
#if defined(_DEBUG)
	if (!initialized || !sceneTextureView || textureWidth <= 0 || textureHeight <= 0)
	{
		return false;
	}

	bool viewHovered = false;

	ImGui::SetNextWindowPos(ImVec2(800.0f, 20.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(480.0f, 320.0f), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Scene View"))
	{
		const ImVec2 availableSize = ImGui::GetContentRegionAvail();
		const float textureAspect = static_cast<float>(textureWidth) / static_cast<float>(textureHeight);

		ImVec2 imageSize = availableSize;
		if (imageSize.x / imageSize.y > textureAspect)
		{
			imageSize.x = imageSize.y * textureAspect;
		}
		else
		{
			imageSize.y = imageSize.x / textureAspect;
		}

		if (imageSize.x > 1.0f && imageSize.y > 1.0f)
		{
			ImGui::Image(
				static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(sceneTextureView)),
				imageSize,
				ImVec2(0.0f, 0.0f),
				ImVec2(1.0f, 1.0f));

			viewHovered = ImGui::IsItemHovered();
		}
	}

	ImGui::End();
	return viewHovered;
#else
	(void)sceneTextureView;
	(void)textureWidth;
	(void)textureHeight;
	return false;
#endif
}
