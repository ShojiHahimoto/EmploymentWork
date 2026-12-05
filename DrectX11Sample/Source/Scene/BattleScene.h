#pragma once

#include "Scene/Scene.h"
#include "Component/CameraComponent.h"
#include "Component/TransformComponent.h"
#include "Data/BattleSetupData.h"
#include "Core/Renderer.h"
#include "System/DebugCameraControlSystem.h"
#include "Core/World.h"
#include "System/BattleResultSystem.h"

class BattleScene : public Scene
{
public:
	BattleScene(int initialWidth, int initialHeight);
	BattleScene(int initialWidth, int initialHeight, const BattleSetup::BattleSetupData& battleSetupData, bool isBattle = true);
	~BattleScene() override = default;

	void Enter() override;
	void DescribeLoad(SceneLoadRequest &request) const override;
	void Exit() override;
	void Update() override;
	void Draw(Renderer& renderer) override;
	void OnResize(int width, int height) override;

	World& GetWorld() override;
	const World& GetWorld() const override;

private:
	/// <summary>トレーニングのリセット位置。</summary>
	enum class TrainingResetPosition
	{
		Center,
		Left,
		Right
	};

	World world;
	BattleRoundState round;
	BattleResultMenu resultMenu;
	std::array<int, 2> visibleRoundPoints{};
	BattleRoundTiming roundTiming;
	std::shared_ptr<const ThrowData> commonThrow;
	/// <summary>ラウンドをまたいで保持する投げスロット。</summary>
	std::unordered_map<std::string, ThrowSlotData> throwSlots;
	int introFrame = 0;
	bool rematchFadeIn = false;
	int endingFrame = 0;
	/// <summary>勝利演出が実際に始まった決着演出フレーム。未開始なら-1。</summary>
	int victoryStartFrame = -1;
	bool roundFadeOut = false;
	bool roundFadeIn = false;
	bool postStopMotionStarted = false;
	bool victoryMotionStarted = false;
	const char* roundBanner = nullptr;
	BattleSetup::BattleSetupData setupData;
	/// <summary>通常対戦ならtrue、トレーニングならfalse。</summary>
	bool isBattle = true;
	/// <summary>直前に指定したリセット位置。方向入力がなければこの位置を使う。</summary>
	TrainingResetPosition trainingResetPosition = TrainingResetPosition::Center;
	int width;
	int height;
	ID3D11ShaderResourceView* hudNumberTexture = nullptr;

	void InitializeBattleHUD();
	void RunInitialWorldSetup();
	void BuildRoundWorld();
	bool TryResetTraining();
	void RunActiveRound();
	void RunRoundIntro();
	void RunRoundEnding();
	bool HasUnfinishedAttack() const;
	void StartRoundEndPoses(int winner, bool knockOut);
	void DrawRoundPresentation();
	void DrawWorldWithCamera(Renderer& renderer, const CameraComponent& camera);
	void DrawBattleHUD(Renderer& renderer);
	void RunResultMenu();
	void RunRematchFadeOut();

#if defined(_DEBUG)
	TransformComponent debugSceneCameraTransform;
	CameraComponent debugSceneCamera;
	DebugCameraControlState debugSceneCameraControlState;
	Renderer::RenderTexture sceneViewRenderTexture;
	bool sceneViewHovered = false;
	int sceneViewWidth = 640;
	int sceneViewHeight = 360;

	void InitializeDebugSceneView();
	void UpdateDebugSceneViewCamera();
	void DrawDebugSceneView(Renderer& renderer);
	void DrawDebugHitBoxes(Renderer& renderer);
#endif
};
