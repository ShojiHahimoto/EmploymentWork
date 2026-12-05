#include "Scene/BattleScene.h"

#include "Component/BattleCameraFollowComponent.h"
#include "Component/BattleTimerComponent.h"
#include "Component/CharacterAttackDataComponent.h"
#include "Data/ThrowData.h"
#include "System/ThrowSystem.h"
#include "Component/HealthGaugeComponent.h"
#include "Component/HitBoxComponent.h"
#include "Component/ModelComponent.h"
#include "Component/MotionPlayerComponent.h"
#include "Component/SkeletonPoseComponent.h"
#include "Component/StateComponent.h"
#include "Component/VelocityComponent.h"
#include "Data/EffectDataLoader.h"
#include "Input/InputSystem.h"
#include "Resource/ModelResource.h"
#include "Scene/BattleSetupScene.h"
#include "Scene/TitleScene.h"
#include "Manager/SceneManager.h"
#include "Manager/FadeManager.h"
#include "System/BattleCameraSystem.h"
#include "System/BattleHUDSystem.h"
#include "System/BattleResultSystem.h"
#include "System/CameraSystem.h"
#include "System/CommandInputSystem.h"
#include "System/DebugCameraControlSystem.h"
#include "System/DebugImGuiSystem.h"
#include "Core/Debugger.h"
#include "System/EmbedResolveSystem.h"
#include "System/EffectRenderSystem.h"
#include "System/EffectSystem.h"
#include "System/HitCollisionSystem.h"
#include "System/HitReactionSystem.h"
#include "System/HitResolveSystem.h"
#include "System/HitStopSystem.h"
#include "System/InputHistorySystem.h"
#include "System/MovementSystem.h"
#include "System/MotionSystem.h"
#include "System/PlayerInvincibilitySystem.h"
#include "System/PlayerFacingSystem.h"
#include "System/PlayerControlSystem.h"
#include "Core/Renderer.h"
#include "Manager/SoundManager.h"
#include "System/SpawnDestroySystem.h"
#include "System/StateUpdateSystem.h"
#include "System/TransformSystem.h"

#include <algorithm>
#include <memory>
#include <vector>

using namespace DirectX::SimpleMath;

namespace
{
	constexpr const char* GoldArmorTexture = "assets/model/Player_01/AlloyAtlas.gold.color.png";
	constexpr float ResultBackdropOpacity = 0.48f;
	constexpr const char* RoundBanners[] = {
		"assets/texture/UI/Parts/Battle/Round_1.png",
		"assets/texture/UI/Parts/Battle/Round_2.png",
		"assets/texture/UI/Parts/Battle/Final_Round.png",
		"assets/texture/UI/Parts/Battle/Fight.png",
		"assets/texture/UI/Parts/Battle/KO.png",
		"assets/texture/UI/Parts/Battle/Double_KO.png",
		"assets/texture/UI/Parts/Battle/Time_Over.png",
		"assets/texture/UI/Parts/Battle/Player1_Win.png",
		"assets/texture/UI/Parts/Battle/Player2_Win.png",
		"assets/texture/UI/Parts/Battle/Draw.png"
	};

	/// <summary>向きに応じた見た目オフセットを含め、通常描画と深度描画で共有するモデルの位置と姿勢を取り出す。</summary>
	/// <param name="world">描画対象のWorld。</param>
	/// <param name="id">モデルを持つオブジェクトID。</param>
	/// <param name="transform">対象のTransform。</param>
	/// <returns>描画するモデル、ワールド行列、ボーン行列。モデルがない場合は空。</returns>
	Renderer::ShadowCaster GetModelDrawData(World &world, GameObjectId id, const TransformComponent &transform)
	{
		const auto *component = world.GetComponent<ModelComponent>(id);
		if (!component)
		{
			return {};
		}

		Renderer::ShadowCaster data;
		data.model = ModelResourceManager::GetModel(component->resourceKey);
		data.world = TransformSystem::GetWorldMatrix(transform);
		const auto *pose = world.GetComponent<SkeletonPoseComponent>(id);
		data.skinningMatrices = pose && pose->initialized ? &pose->skinningMatrices : nullptr;

		const auto *motion = world.GetComponent<MotionPlayerComponent>(id);
		const auto *state = world.GetComponent<StateComponent>(id);
		// モーションと床補正を描画位置に加える。
		Vector3 drawOffset = motion ? motion->visualRootOffset : Vector3::Zero;
		if (state)
		{
			drawOffset.y += state->visualFloorOffsetY;
			if (state->facingDirection == FacingDirection::Left)
			{
				drawOffset.x = -drawOffset.x;
			}

		}
		if (drawOffset != Vector3::Zero)
		{
			data.world = data.world * Matrix::CreateTranslation(drawOffset);
		}

		return data;
	}
}

/// <summary>
/// BattleScene を現在の描画サイズで初期化する。
/// </summary>
/// <param name="initialWidth">初期ウィンドウ幅。</param>
/// <param name="initialHeight">初期ウィンドウ高さ。</param>
BattleScene::BattleScene(int initialWidth, int initialHeight)
	: setupData(BattleSetup::CreateDefaultBattleSetupData())
	, width(initialWidth)
	, height(initialHeight)
{
}

/// <summary>
/// BattleScene を現在の描画サイズとバトル開始設定で初期化する。
/// </summary>
/// <param name="initialWidth">初期ウィンドウ幅。</param>
/// <param name="initialHeight">初期ウィンドウ高さ。</param>
/// <param name="battleSetupData">1P/2Pの入力デバイスとキャラ選択情報。</param>
/// <param name="isBattle">通常対戦ならtrue。</param>
BattleScene::BattleScene(int initialWidth, int initialHeight, const BattleSetup::BattleSetupData& battleSetupData, bool isBattle)
	: setupData(battleSetupData)
	, isBattle(isBattle)
	, width(initialWidth)
	, height(initialHeight)
{
}

/// <summary>対戦開始前に必要なモデル、画像、音源、対戦データを要求する。</summary>
/// <param name="request">ワーカーへ渡すロード要求。</param>
void BattleScene::DescribeLoad(SceneLoadRequest &request) const
{
	request.bgmId = SoundIds::BattleBgm01;
	request.models.push_back({"Debugman", "assets/model/Debugman/Akai.fbx"});
	request.textures.emplace_back("assets/texture/number.png");
	request.uiImageIds = {"button", "button_primary"};
	for (const char* path : RoundBanners)
	{
		request.textures.emplace_back(path);
	}
	for (const char* path : BattleHUDSystem::TexturePaths)
	{
		request.textures.emplace_back(path);
	}
	request.optionalTextures.emplace_back(GoldArmorTexture);
	request.effectIds = {"HitSpark", "GuardSpark"};
	request.prepareScene = []
	{
		auto resultMusic = std::make_shared<SoundManager::PreparedSound>(
			SoundManager::PrepareSound(SoundIds::ResultBgm01));
		auto normalHit = std::make_shared<SoundManager::PreparedSound>(
			SoundManager::PrepareSound(SoundIds::HitNormal));
		auto hardHit = std::make_shared<SoundManager::PreparedSound>(
			SoundManager::PrepareSound(SoundIds::HitHard));

		PreparedSceneLoad result;
		auto throwData = std::make_shared<ThrowData>();
		const bool loadedThrow = LoadCommonThrowData(*throwData);
		if (loadedThrow)
		{
			result.motionIds.push_back(throwData->motionDataId);
		}

		std::unordered_map<std::string, ThrowSlotData> slots;
		// 作成済みの投げと両役のモーションをロード対象に入れる。
		for (const bool back : {false, true})
		{
			for (int index = 0; index < ThrowSlotCount; ++index)
			{
				const auto id = BuildThrowSlotId(back, index);
				ThrowSlotData slot;
				if (LoadThrowSlot(id, slot))
				{
					result.motionIds.push_back(BuildThrowMotionId(id, false));
					result.motionIds.push_back(BuildThrowMotionId(id, true));
					slots.emplace(id, std::move(slot));
				}
			}
		}

		result.apply = [normalHit, hardHit, resultMusic, throwData, loadedThrow, slots = std::move(slots)](Scene &scene)
		{
			if (loadedThrow)
			{
				static_cast<BattleScene&>(scene).commonThrow = throwData;
			}

			auto &sound = SoundManager::GetInstance();
			static_cast<BattleScene&>(scene).throwSlots = slots;
			sound.RegisterSound(SoundIds::ResultBgm01, std::move(*resultMusic), true, true);
			sound.RegisterSound(SoundIds::HitNormal, std::move(*normalHit), false, false);
			sound.RegisterSound(SoundIds::HitHard, std::move(*hardHit), false, false);
		};

		return result;
	};
	request.motionIds = {"Common/Idle", "Common/WalkForward", "Common/WalkBack", "Common/Crouch",
						 "Common/Guard", "Common/CrouchGuard", "Common/JumpStart", "Common/JumpLoop",
						 "Common/Hitstun", "Common/AirHitstun", "Common/AirToDown", "Common/Down", "Common/Wakeup", "Common/Win",
						 ThrowSystem::WaitMotion, ThrowSystem::CaughtMotion, ThrowSystem::EscapeMotion,
						 ThrowSystem::CounteredMotion, ThrowData::AttackerMotionId, ThrowData::DefenderMotionId};

	for (const auto &player : setupData.players)
	{
		request.characterFolders.push_back(player.characterFolderPath.empty()
			? BattleSetup::BuildCharacterFolderPath(0) : player.characterFolderPath);
	}
}

/// <summary>準備済み素材を使って対戦用のWorldとカメラを初期化する。</summary>
void BattleScene::Enter()
{
	//キーコンを取得
	Input::InputSystem::SetBindings(BattleSetup::BuildInputBindings(setupData, !isBattle));
	//アクションマップをゲームプレイに変更
	Input::InputSystem::SetActionMap(Input::InputActionMapId::Gameplay);

	//ラウンド情報を初期化
	round = {};
	resultMenu = {};
	visibleRoundPoints = {};
	trainingResetPosition = TrainingResetPosition::Center;
	trainingSidesSwapped = false;
	pauseMenu = {};
	//ラウンド中の演出の時間を取得
	roundTiming = BattleResultSystem::LoadTiming();
	//サウンド初期化
	//ラウンドごとにサウンドが再起動しないように他とは別で初期化する
#if defined(_DEBUG)
	InitializeDebugSceneView();
#endif
	//ラウンドを開始する
	BuildRoundWorld();
}

/// <summary>試合の得点と対戦設定を保持し、ラウンド用のプレイヤー・カメラ・HUDを初期化する。</summary>
void BattleScene::BuildRoundWorld()
{
	//ワールドを初期化
	world.Clear();
	world.SetCommonThrow(commonThrow);
	world.throwSlots = throwSlots;
	//カメラを生成
	GameObjectId cameraId = world.CreateTransform("MainCamera");
	world.AddComponent<BattleCameraFollowComponent>(cameraId);
	TransformComponent* cameraTransform = world.GetTransform(cameraId);
	if (cameraTransform)
	{
		TransformSystem::SetLocalPosition(*cameraTransform, Vector3(0.0f, 8.0f, -20.0f));
		TransformSystem::SetLocalEulerRotationDegrees(*cameraTransform, Vector3(0.0f, 0.0f, 0.0f));
	}

	//追跡対象にプレイヤーを登録
	const auto preparedCharacter = [this](const std::string &folder)
	{
		return FindSceneCharacter(folder.empty() ? BattleSetup::BuildCharacterFolderPath(0) : folder);
	};

	//プレイヤー生成
	world.RequestSpawn(
		SpawnType::DebugPlayer,
		"DebugPlayer",
		Vector3(-4.0f, 0.0f, 8.0f),
		Vector3(0.0f, 0.0f, 0.0f),
		setupData.players[0].characterFolderPath,
		preparedCharacter(setupData.players[0].characterFolderPath));

	world.RequestSpawn(
		SpawnType::DebugPlayer2,
		"DebugPlayer2",
		Vector3(4.0f, 0.0f, 8.0f),
		Vector3(0.0f, 0.0f, 0.0f),
		setupData.players[1].characterFolderPath,
		preparedCharacter(setupData.players[1].characterFolderPath));

	//world.RequestSpawn(
	//	SpawnType::DebugCube,
	//	"DebugCube",
	//	Vector3(0.0f, 0.0f, 6.0f),
	//	Vector3(20.0f, 32.0f, 0.0f));

	//HUD初期化
	InitializeBattleHUD();

	//カメラシステムにカメラ登録
	CameraComponent camera;
	const float aspectRatio = static_cast<float>(width) / static_cast<float>(height);
	CameraSystem::SetPerspective(camera, 45.0f, aspectRatio, 0.1f, 1000.0f);
	world.SetActiveCamera(cameraId, camera);

	introFrame = 0;
	endingFrame = 0;
	victoryStartFrame = -1;
	roundFadeOut = false;
	postStopMotionStarted = false;
	victoryMotionStarted = false;
	roundBanner = nullptr;
	//ラウンド演出による遅延を計算
	roundFadeIn = round.number > 1 || rematchFadeIn;
	if (roundFadeIn)
	{
		FadeManager::GetInstance().Start(1, 0, roundTiming.fadeInFrames);
	}
	if (isBattle)
	{
		// 通常対戦だけ開幕演出とタイマーを開始する。
		BattleResultSystem::BeginRound(world, round,
			roundTiming.roundIntroDelayFrames + roundTiming.roundDisplayFrames +
			roundTiming.roundToFightFrames + roundTiming.fightDisplayFrames + roundTiming.fightToControlFrames);
	}
	RunInitialWorldSetup();
}

/// <summary>
/// BattleScene が保持するデバッグ描画リソースと World を破棄する。
/// </summary>
void BattleScene::Exit()
{
#if defined(_DEBUG)
	Renderer::ReleaseRenderTexture(sceneViewRenderTexture);
#endif
	hudNumberTexture = nullptr;
	EffectRenderSystem::ReleaseResources();
	world.Clear();
}

void BattleScene::Update()
{
	if (UpdatePauseMenu())
	{
		return;
	}

#if defined(_DEBUG)
	UpdateDebugSceneViewCamera();
#endif

	if (!isBattle && TryResetTraining())
	{
		return;
	}

	//決着がついた場合ラウンド終了演出を開始
	if (resultMenu.choice == BattleResultChoice::Rematch)
	{
		RunRematchFadeOut();
	}
	else if (resultMenu.active)
	{
		RunResultMenu();
	}
	else if (round.endReason != RoundEndReason::None)
	{
		RunRoundEnding();
	}
	//待機時間が発生している場合待機時間の処理を進める
	else if (roundFadeIn || round.waitFrames > 0)
	{
		RunRoundIntro();
	}
	//通常のラウンド処理（バトル処理）
	else
	{
		RunActiveRound();
	}
}

/// <summary>ポーズの開閉と、開いた選手のメニュー入力を処理する。</summary>
/// <returns>今フレームの対戦更新を止める場合はtrue。</returns>
bool BattleScene::UpdatePauseMenu()
{
	if (!pauseMenu.active)
	{
		if (round.endReason != RoundEndReason::None || roundFadeIn || resultMenu.active
			|| resultMenu.choice != BattleResultChoice::None)
		{
			return false;
		}

		// 同時なら1Pをメニューの操作側にする。
		for (int side = 0; side < World::BattlePlayerCount; ++side)
		{
			if (setupData.players[side].cpuControlled ||
				!Input::InputSystem::GetActionState(side, Input::InputActionId::Pause).trigger)
			{
				continue;
			}

			pauseMenu = {};
			pauseMenu.active = true;
			pauseMenu.ownerSide = side;
			pauseMenu.previousSubmit = true;
			return true;
		}
		return false;
	}

	const int side = pauseMenu.ownerSide;
	if (Input::InputSystem::GetActionState(side, Input::InputActionId::Pause).trigger)
	{
		pauseMenu.active = false;
		return true;
	}

	// ゲームプレイのマップを保ち、操作側のUIアクションだけを読む。
	const auto& device = setupData.players[side].device;
	const int gamepad = device.kind == BattleSetup::InputDeviceKind::Keyboard ? -1 : device.gamepadIndex;
	const auto input = Input::InputSystem::ReadDeviceUIActions(gamepad, true);
	const auto axis = input.actions[static_cast<size_t>(Input::InputActionId::Move)].value.axis;
	const int direction = axis.y > 0.5f ? -1 : axis.y < -0.5f ? 1 : 0;
	if (direction != 0 && direction != pauseMenu.previousDirection)
	{
		pauseMenu.selectedIndex = std::clamp(pauseMenu.selectedIndex + direction, 0, 3);
	}
	pauseMenu.previousDirection = direction;

	const bool submit = input.actions[static_cast<size_t>(Input::InputActionId::Submit)].value.IsActive(
		Input::InputSystem::GetSettings().buttonThreshold);
	const bool confirmed = submit && !pauseMenu.previousSubmit;
	pauseMenu.previousSubmit = submit;
	if (!confirmed)
	{
		return true;
	}

	// 決定した項目を処理し、このフレームでは対戦を進めない。
	pauseMenu.active = false;
	switch (pauseMenu.selectedIndex)
	{
	case 1:
		if (isBattle)
		{
			RequestRematch();
		}
		else
		{
			SwapTrainingPositions();
			trainingSidesSwapped = !trainingSidesSwapped;
		}
		break;
	case 2:
		SceneManager::GetInstance().RequestChangeScene(std::make_unique<BattleSetupScene>(width, height, setupData, isBattle));
		break;
	case 3:
		SceneManager::GetInstance().RequestChangeScene(std::make_unique<TitleScene>(width, height));
		break;
	default:
		break;
	}
	return true;
}

/// <summary>トレーニング中の二人のX座標だけを交換する。</summary>
void BattleScene::SwapTrainingPositions()
{
	auto* first = world.GetTransform(world.GetBattlePlayerId(0));
	auto* second = world.GetTransform(world.GetBattlePlayerId(1));
	if (!first || !second)
	{
		return;
	}

	auto firstPosition = TransformSystem::GetLocalPosition(*first);
	auto secondPosition = TransformSystem::GetLocalPosition(*second);
	std::swap(firstPosition.x, secondPosition.x);
	TransformSystem::SetLocalPosition(*first, firstPosition);
	TransformSystem::SetLocalPosition(*second, secondPosition);
	TransformSystem::UpdateWorldTransforms(world.GetGameObjects());
}

/// <summary>操作側のリセット入力を受け、記憶した位置でトレーニングを初期化する。</summary>
/// <returns>今フレームにリセットした場合はtrue。</returns>
bool BattleScene::TryResetTraining()
{
	constexpr float directionThreshold = 0.5f;
	// 1Pから調べ、同時入力でも最初の要求だけを使う。
	for (int side = 0; side < World::BattlePlayerCount; ++side)
	{
		if (setupData.players[side].cpuControlled ||
			!Input::InputSystem::GetActionState(side, Input::InputActionId::TrainingReset).trigger)
		{
			continue;
		}

		// 左右を優先し、どの方向もなければ直前の位置を維持する。
		const auto axis = Input::InputSystem::GetActionState(side, Input::InputActionId::Move).value.axis;
		if (axis.x > directionThreshold)
		{
			trainingResetPosition = TrainingResetPosition::Right;
		}
		else if (axis.x < -directionThreshold)
		{
			trainingResetPosition = TrainingResetPosition::Left;
		}
		else if (axis.y < -directionThreshold)
		{
			trainingResetPosition = TrainingResetPosition::Center;
		}

		BuildRoundWorld();
		return true;
	}

	return false;
}

/// <summary>ラウンド開始時の演出。開幕表示と待機モーションを進め、最後の待ち時間まで対戦操作を止める。</summary>
void BattleScene::RunRoundIntro()
{
	//フェードイン中は演出の時間を進めないために分岐
	if (roundFadeIn)
	{
		//フェードイン中もモーションは動かす
		if (!FadeManager::GetInstance().IsFinished())
		{
			MotionSystem::Update(world);
			return;
		}

		roundFadeIn = false;
		//再戦時はBGMをかけ直す
		if (rematchFadeIn)
		{
			SoundManager::GetInstance().PlayBGM(SoundIds::BattleBgm01);
			rematchFadeIn = false;
		}

		if (round.waitFrames <= 0)
		{
			return;
		}
	}

	//演出時間を計算する
	const auto& timing = roundTiming;
	const int roundStart = timing.roundIntroDelayFrames;
	const int fightStart = roundStart + timing.roundDisplayFrames + timing.roundToFightFrames;
	//ラウンド開始時のバナーを選択する
	roundBanner = nullptr;
	if (introFrame >= roundStart && introFrame < roundStart + timing.roundDisplayFrames)
	{
		roundBanner = RoundBanners[std::clamp(round.number - 1, 0, 2)];
	}
	else if (introFrame >= fightStart && introFrame < fightStart + timing.fightDisplayFrames)
	{
		roundBanner = RoundBanners[3];
	}

	//演出による操作停止中もモーションは更新する
	MotionSystem::Update(world);
	++introFrame;
	//待機時間計測を進める
	BattleResultSystem::AdvanceWait(world, round);
}

/// <summary>ラウンド決着演出。操作を停止したまま、決着表示・モーション・暗転を順に進める。</summary>
void BattleScene::RunRoundEnding()
{
	//時間を計測
	const auto& timing = roundTiming;
	const bool doubleKO = round.endReason == RoundEndReason::DoubleKnockOut;
	const bool timeOver = round.endReason == RoundEndReason::TimeOver;
	const int displayEnd = timing.roundEndDisplayDelayFrames + timing.roundEndDisplayFrames;
	const int release = timeOver ? 0 : displayEnd;
	const auto result = world.GetBattleResult();
	const auto match = BattleResultSystem::GetMatchResult(round);
	const int winner = result == BattleResult::Player1Win ? 0 : (result == BattleResult::Player2Win ? 1 : -1);
	const int victoryStart = std::max(displayEnd + timing.roundEndAfterDisplayFrames, release +
		(doubleKO ? timing.doubleKnockoutDownFrames : timing.releaseToVictoryFrames));
	const bool matchFinished = match != BattleResult::None;
	const int victoryFrames = winner >= 0 ? timing.victoryMotionFrames : 0;
	const int framesBeforeFade = matchFinished ? timing.matchResultDisplayFrames : victoryFrames;

	if (matchFinished && endingFrame == displayEnd)
	{
		SoundManager::GetInstance().StopBGM();
	}

	//バナーを選択する
	roundBanner = nullptr;
	if (!roundFadeOut && endingFrame >= timing.roundEndDisplayDelayFrames && endingFrame < displayEnd)
	{
		roundBanner = RoundBanners[timeOver ? 6 : (doubleKO ? 5 : 4)];
	}

	if (!postStopMotionStarted && endingFrame >= release)
	{
		world.ClearHitStop();
		BattleHUDSystem::Update(world, width, height, false);
		postStopMotionStarted = true;
	}

	if (postStopMotionStarted && victoryStartFrame < 0)
	{
		// 入力と新規ヒットを止めたまま、決着時の行動を進める。
		StateUpdateSystem::UpdateAfterRoundEnd(world, winner, !timeOver);
		PlayerControlSystem::Update(world);
		MovementSystem::Update(world);
		EmbedResolveSystem::Update(world, false);

		// 拘束中の移動を反映してから描画姿勢を更新する。
		MotionSystem::EvaluateBattleFloor(world, true);
		EmbedResolveSystem::ResolvePoseGround(world, false);
		ThrowSystem::UpdateAfterRoundEnd(world);
		MotionSystem::EvaluateBattleFloor(world, false);
		EmbedResolveSystem::ResolvePoseGround(world);

		// 技が終わり、設定した待ち時間も過ぎたら勝利演出を始める。
		if (endingFrame >= victoryStart && !HasUnfinishedAttack())
		{
			StartRoundEndPoses(winner, !timeOver);
			victoryStartFrame = endingFrame;
			if (matchFinished)
			{
				SoundManager::GetInstance().PlayBGM(SoundIds::ResultBgm01);
			}
		}
	}

	if (!roundFadeOut && victoryStartFrame >= 0)
	{
		visibleRoundPoints = round.points;
		const int victoryFrame = endingFrame - victoryStartFrame;
		if (!victoryMotionStarted && winner >= 0 && (matchFinished || victoryFrames > 0))
		{
			auto* motion = world.GetComponent<MotionPlayerComponent>(world.GetBattlePlayerId(winner));
			if (motion)
			{
				*motion = {};
				motion->motionDataId = "Common/Win";
				motion->looping = false;
				victoryMotionStarted = true;
			}
		}

		if (matchFinished && victoryFrame < framesBeforeFade)
		{
			roundBanner = RoundBanners[match == BattleResult::Draw ? 9 : (match == BattleResult::Player1Win ? 7 : 8)];
		}

		bool skip = false;
		const bool canSkip = matchFinished
			? victoryFrame < framesBeforeFade
			: victoryMotionStarted && victoryFrame > 0 && victoryFrame < victoryFrames;
		if (canSkip)
		{
			for (int side = 0; side < World::BattlePlayerCount; ++side)
			{
				for (int action = 0; action < static_cast<int>(Input::InputActionId::Count); ++action)
				{
					skip |= Input::InputSystem::GetActionState(side, static_cast<Input::InputActionId>(action)).trigger;
				}
			}
		}

		if (skip || victoryFrame >= framesBeforeFade)
		{
			roundBanner = nullptr;
			roundFadeOut = true;
			FadeManager::GetInstance().Start(0, matchFinished ? ResultBackdropOpacity : 1.0f, timing.fadeOutFrames);
		}
	}

	if (victoryStartFrame >= 0 && endingFrame > victoryStartFrame)
	{
		MovementSystem::Update(world);
		EmbedResolveSystem::Update(world, false);
		// 決着後も再生を進めずに床との接触を調べる。
		MotionSystem::EvaluateBattleFloor(world, true, false);
		EmbedResolveSystem::ResolvePoseGround(world, false);
		for (int side = 0; side < World::BattlePlayerCount; ++side)
		{
			const auto id = world.GetBattlePlayerId(side);
			auto* motion = world.GetComponent<MotionPlayerComponent>(id);
			const auto* state = world.GetComponent<StateComponent>(id);
			if (motion && state && state->isGrounded && motion->motionDataId == "Common/JumpLoop")
			{
				const bool down = !timeOver && (doubleKO || side != winner);
				*motion = {};
				motion->motionDataId = down ? "Common/AirToDown" : "Common/Idle";
				motion->holdFinalFrame = down;
			}
		}

		// 決着演出の姿勢と床補正を更新する。
		MotionSystem::EvaluateBattleFloor(world, false, false);
		EmbedResolveSystem::ResolvePoseGround(world);
	}

	if (postStopMotionStarted)
	{
		// 停止解除後は追従位置を描画用のビュー行列まで反映する。
		BattleCameraSystem::Update(world);
		TransformSystem::UpdateWorldTransforms(world.GetGameObjects());
		if (world.HasActiveCamera())
		{
			const auto* cameraTransform = world.GetTransform(world.GetActiveCameraId());
			if (cameraTransform)
			{
				CameraSystem::Update(world.GetActiveCamera(), *cameraTransform);
			}
		}
	}

	if (roundFadeOut)
	{
		if (FadeManager::GetInstance().IsFinished())
		{
			if (match != BattleResult::None)
			{
				resultMenu.active = true;
				Input::InputSystem::SetActionMap(Input::InputActionMapId::UI);
				roundFadeOut = false;
				FadeManager::GetInstance().Start(0, 0, 0);
				roundBanner = RoundBanners[match == BattleResult::Draw ? 9 : (match == BattleResult::Player1Win ? 7 : 8)];
			}
			else
			{
				++round.number;
				BuildRoundWorld();
			}

			return;
		}
	}

	++endingFrame;
}

/// <summary>進行中の打撃、投げ始動、着地硬直、成立済みの投げが残っているか調べる。</summary>
/// <returns>勝利演出で上書きできない行動が残っている場合はtrue。</returns>
bool BattleScene::HasUnfinishedAttack() const
{
	const auto phase = world.throwPair.phase;
	if (phase == ThrowPhase::Executing || phase == ThrowPhase::TechRecovery)
	{
		return true;
	}

	for (int side = 0; side < World::BattlePlayerCount; ++side)
	{
		const auto* state = world.GetComponent<StateComponent>(world.GetBattlePlayerId(side));
		if (state && StateUpdateSystem::IsFinishingAttack(state->currentActionState))
		{
			return true;
		}
	}

	return false;
}

/// <summary>残りの技が終わった両者を勝利演出用の姿勢に切り替える。</summary>
/// <param name="winner">勝者側。引き分けの場合は-1。</param>
/// <param name="knockOut">HPによる決着の場合はtrue。</param>
void BattleScene::StartRoundEndPoses(int winner, bool knockOut)
{
	for (int side = 0; side < World::BattlePlayerCount; ++side)
	{
		const auto id = world.GetBattlePlayerId(side);
		auto* state = world.GetComponent<StateComponent>(id);
		auto* motion = world.GetComponent<MotionPlayerComponent>(id);
		if (!state || !motion)
		{
			continue;
		}

		const bool down = knockOut && side != winner;
		if (down && state->currentActionState == PlayerActionState::Down)
		{
			// すでに倒れている場合は再生位置を維持する。
			motion->holdFinalFrame = true;
			continue;
		}

		if (auto* velocity = world.GetComponent<VelocityComponent>(id))
		{
			MovementSystem::SetVelocityX(*velocity, 0);
			MovementSystem::SetVelocityZ(*velocity, 0);
		}

		// 空中の選手は着地まで落下姿勢を再生する。
		const bool airborne = !state->isGrounded;
		state->currentActionState = airborne ? PlayerActionState::Fall
			: (down ? PlayerActionState::Down : PlayerActionState::Idle);
		*motion = {};
		motion->motionDataId = airborne ? "Common/JumpLoop" : (down ? "Common/Down" : "Common/Idle");
		motion->looping = airborne || !down;
		motion->holdFinalFrame = !airborne && down;
	}
}

/// <summary>ラウンド演出の文字と暗転を描画する。</summary>
void BattleScene::DrawRoundPresentation()
{
	if (roundBanner)
	{
		auto* texture = FindSceneTexture(roundBanner);
		int textureWidth = 0;
		int textureHeight = 0;
		Renderer::GetTextureSize(texture, textureWidth, textureHeight);
		const float scale = std::min(width / 1600.0f, height / 900.0f) * 0.53f;
		const int w = static_cast<int>(textureWidth * scale);
		const int h = static_cast<int>(textureHeight * scale);
		const int x = (width - w) / 2;
		const int y = static_cast<int>(height * 0.31f);
		Renderer::DrawTextureRegion(texture, {x, y, x + w, y + h}, {0, 0, textureWidth, textureHeight},
			Color(1, 1, 1, 1));
	}
}

/// <summary>操作可能なラウンドを1フレーム進め、ダメージ反映後に決着を判定する。</summary>
void BattleScene::RunActiveRound()
{
	roundBanner = nullptr;
	SpawnDestroySystem::Update(world);
	const bool hitStopActive = world.IsHitStopActive();

	if (!hitStopActive)
	{
		PlayerFacingSystem::Update(world);
	}

	// 入力履歴を更新する
	InputHistorySystem::Update(world);
	// コマンドが成立したかを判別する
	CommandInputSystem::Update(world);

	// ヒットストップ中は対戦オブジェクトの状態・移動・判定・モーションだけを止める。
	// 入力履歴、タイマー、HUD、Debug 表示は止めず、硬直明けの先行入力や演出確認を保つ。
	if (!hitStopActive)
	{
		// 今フレームのプレイヤーの状態を決定
		StateUpdateSystem::Update(world);
		// 決定した状態に基づき、行動ごとの処理を行う
		PlayerControlSystem::Update(world);
		// Velocity を Transform に反映する
		MovementSystem::Update(world);
		// 壁と押し合いを補正する。
		EmbedResolveSystem::Update(world, false);
		// ヒット判定の前に、再生を進めずに接地を処理する。
		MotionSystem::EvaluateBattleFloor(world, true);
		EmbedResolveSystem::ResolvePoseGround(world, false);
		// プレイヤーの状態を元に、今フレーム攻撃を受けるかを記録する
		PlayerInvincibilitySystem::Update(world);
		// 当たり判定を検証し、ヒット結果を作成する
		HitCollisionSystem::Update(world);
		// ヒット結果を元に、ダメージやスタン値に反映する
		HitResolveSystem::Update(world);
		// 攻撃を食らった場合、吹っ飛び用の値をVelocityに記録する
		HitReactionSystem::Update(world);
		// 投げに関する処理を行う
		ThrowSystem::Update(world);
		// プレイヤーが攻撃を受ける状態かを記録する
		PlayerInvincibilitySystem::Update(world);
		// 確定姿勢で接地と描画補正を更新する。
		MotionSystem::EvaluateBattleFloor(world, false);
		EmbedResolveSystem::ResolvePoseGround(world);
		BattleCameraSystem::Update(world);
		// Transformコンポーネントの値を元に、画面に反映する
		TransformSystem::UpdateWorldTransforms(world.GetGameObjects());
	}

	if (isBattle)
	{
		BattleResultSystem::Update(world, round);
	}
	else
	{
		// 黄色を保持しなくなった選手をHUD更新の前に回復する。
		HitResolveSystem::RestoreTrainingHealth(world);
	}
	if (round.endReason != RoundEndReason::None && round.endReason != RoundEndReason::TimeOver)
	{
		world.ClearHitStop();
		world.RequestHitStop(HitStopLevel::SpecialAttack,
			roundTiming.roundEndDisplayDelayFrames + roundTiming.roundEndDisplayFrames);
	}
	EffectSystem::Update(world);
	BattleHUDSystem::Update(world, width, height);

	if (hitStopActive && round.endReason == RoundEndReason::None)
	{
		HitStopSystem::Update(world);
	}

	if (world.HasActiveCamera())
	{
		CameraComponent& camera = world.GetActiveCamera();
		TransformComponent* cameraTransform = world.GetTransform(world.GetActiveCameraId());
		if (cameraTransform)
		{
			CameraSystem::Update(camera, *cameraTransform);
		}
	}

}

/// <summary>
/// メインカメラで BattleScene の World を描画し、Debug ビルドでは SceneView と ImGui も描画する。
/// </summary>
/// <param name="renderer">描画に使用する Renderer。</param>
void BattleScene::Draw(Renderer& renderer)
{
	if (!world.HasActiveCamera())
	{
		return;
	}

	const CameraComponent& camera = world.GetActiveCamera();
	std::vector<Renderer::ShadowCaster> casters;
	casters.reserve(2);
	for (const auto &object : world.GetGameObjects())
	{
		if (object.tag != GameObjectTag::Player)
		{
			continue;
		}

		const auto *transform = world.GetTransform(object.id);
		if (transform)
		{
			casters.push_back(GetModelDrawData(world, object.id, *transform));
		}
	}

	const float stageCenterX = (EmbedResolveSystem::StageMinX + EmbedResolveSystem::StageMaxX) * 0.5f;
	renderer.DrawShadowMap(casters, Vector3(stageCenterX, 5.0f, 8.0f),
						   EmbedResolveSystem::StageMaxX - EmbedResolveSystem::StageMinX + 38.0f);
	DrawWorldWithCamera(renderer, camera);
	EffectRenderSystem::Draw(world, camera);

#if defined(_DEBUG)
	DrawDebugSceneView(renderer);
	renderer.SetViewProjection(camera.viewMatrix, camera.projectionMatrix);
	DrawDebugHitBoxes(renderer);
#endif

	DrawBattleHUD(renderer);
	if (resultMenu.active || pauseMenu.active)
	{
		Renderer::DrawScreenRect({0, 0, width, height}, Color(0, 0, 0, ResultBackdropOpacity));
	}

	if (pauseMenu.active)
	{
		BattleHUDSystem::DrawPauseMenu(renderer, width, height, isBattle, pauseMenu.selectedIndex);
		return;
	}

	DrawRoundPresentation();
	if (resultMenu.active)
	{
		BattleHUDSystem::DrawResultMenu(renderer, width, height, setupData, resultMenu);
	}

	DebugImGuiSystem::DrawSpawnWindow(world);
	DebugImGuiSystem::DrawWorldInspector(world);
#if defined(_DEBUG)
	DebugImGuiSystem::DrawHitBoxDebugWindow();
#endif
}

/// <summary>
/// 指定カメラの View / Projection を使って World 内の描画対象を描画する。
/// </summary>
/// <param name="renderer">描画に使用する Renderer。</param>
/// <param name="camera">描画視点として使う CameraComponent。</param>
void BattleScene::DrawWorldWithCamera(Renderer& renderer, const CameraComponent& camera)
{
	renderer.SetViewProjection(camera.viewMatrix, camera.projectionMatrix);
	renderer.DrawTrainingRoomBackground(EmbedResolveSystem::StageMinX, EmbedResolveSystem::StageMaxX,
										-30.0f, 56.0f, 48.0f, 5.0f, true);

	const auto secondPlayer = world.GetBattlePlayerId(1);
	const Renderer::ModelAlbedoOverride goldArmor{"AlloyAtlas.color.png", FindSceneTexture(GoldArmorTexture)};
	for (GameObject& object : world.GetGameObjects())
	{
		if (object.id == world.GetActiveCameraId())
		{
			continue;
		}

		if (object.tag == GameObjectTag::UI || object.tag == GameObjectTag::Effect)
		{
			continue;
		}

		TransformComponent* transform = world.GetTransform(object.id);
		if (transform)
		{
			const auto data = GetModelDrawData(world, object.id, *transform);
			const auto* armor = object.id == secondPlayer ? &goldArmor : nullptr;
			if (data.model && renderer.DrawModel(*data.model, data.world, Color(1, 1, 1, 1), false,
				data.skinningMatrices, armor))
			{
				continue;
			}

			renderer.DrawDebugCube(TransformSystem::GetWorldMatrix(*transform));
		}
	}
}

/// <summary>
/// BattleScene 内で使う仮 HUD 用 GameObject と数字テクスチャを初期化する。
/// </summary>
void BattleScene::InitializeBattleHUD()
{
	GameObjectId timerId = world.CreateTransform("BattleTimer");
	if (GameObject* timerObject = world.GetGameObject(timerId))
	{
		timerObject->tag = GameObjectTag::UI;
	}
	world.AddComponent<BattleTimerComponent>(timerId);

	GameObjectId player1GaugeId = world.CreateTransform("Player1HealthGauge");
	if (GameObject* player1GaugeObject = world.GetGameObject(player1GaugeId))
	{
		player1GaugeObject->tag = GameObjectTag::UI;
	}
	HealthGaugeComponent player1Gauge;
	player1Gauge.targetPlayerIndex = 0;
	world.AddComponent<HealthGaugeComponent>(player1GaugeId, player1Gauge);

	GameObjectId player2GaugeId = world.CreateTransform("Player2HealthGauge");
	if (GameObject* player2GaugeObject = world.GetGameObject(player2GaugeId))
	{
		player2GaugeObject->tag = GameObjectTag::UI;
	}
	HealthGaugeComponent player2Gauge;
	player2Gauge.targetPlayerIndex = 1;
	world.AddComponent<HealthGaugeComponent>(player2GaugeId, player2Gauge);

	hudNumberTexture = FindSceneTexture("assets/texture/number.png");
}

/// <summary>
/// Enter 直後に必要な生成反映とキャッシュ更新だけを実行する。
/// </summary>
void BattleScene::RunInitialWorldSetup()
{
	SpawnDestroySystem::Update(world);
	if (!isBattle && trainingSidesSwapped)
	{
		// 再生成した選手を交代後の並びに置き、初期待機の向きを揃える。
		SwapTrainingPositions();
		PlayerFacingSystem::Update(world);
		PlayerControlSystem::Update(world);
	}
	if (!isBattle && trainingResetPosition != TrainingResetPosition::Center)
	{
		EmbedResolveSystem::PlacePlayersAtWall(world, trainingResetPosition == TrainingResetPosition::Right,
			trainingSidesSwapped ? 1 : 0);
	}

	MotionSystem::EvaluateBattleFloor(world, false);
	for (int side = 0; side < World::BattlePlayerCount; ++side)
	{
		const auto id = world.GetBattlePlayerId(side);
		if (auto* state = world.GetComponent<StateComponent>(id))
		{
			const auto* motion = world.GetComponent<MotionPlayerComponent>(id);
			// 初期姿勢から基準の描画高さを決める。
			state->neutralFloorOffsetY = -state->poseFloorOffsetY + (motion ? motion->visualRootOffset.y : 0.0f);
		}
	}

	EmbedResolveSystem::ResolvePoseGround(world);
	BattleCameraSystem::Update(world, !isBattle);
	BattleHUDSystem::Update(world, width, height);
	TransformSystem::UpdateWorldTransforms(world.GetGameObjects());

	if (world.HasActiveCamera())
	{
		CameraComponent& camera = world.GetActiveCamera();
		TransformComponent* cameraTransform = world.GetTransform(world.GetActiveCameraId());
		if (cameraTransform)
		{
			CameraSystem::Update(camera, *cameraTransform);
		}
	}
}

/// <summary>
/// BattleScene の HPバーとタイマーをゲームビューに重ねて描画する。
/// </summary>
void BattleScene::DrawBattleHUD(Renderer& renderer)
{
	BattleHUDSystem::Textures textures{};
	for (size_t index = 0; index < textures.size(); ++index)
	{
		textures[index] = FindSceneTexture(BattleHUDSystem::TexturePaths[index]);
	}

	BattleHUDSystem::Draw(renderer, world, width, height, hudNumberTexture, textures, visibleRoundPoints, isBattle, setupData);
}

/// <summary>
/// 画面サイズ変更に合わせて BattleScene のメインカメラのアスペクト比を更新する。
/// </summary>
/// <param name="newWidth">新しい幅。</param>
/// <param name="newHeight">新しい高さ。</param>
void BattleScene::OnResize(int newWidth, int newHeight)
{
	if (newWidth <= 0 || newHeight <= 0)
	{
		return;
	}

	width = newWidth;
	height = newHeight;

	if (world.HasActiveCamera())
	{
		const float aspectRatio = static_cast<float>(width) / static_cast<float>(height);
		CameraSystem::SetAspectRatio(world.GetActiveCamera(), aspectRatio);

		BattleCameraSystem::Update(world);
		BattleHUDSystem::Update(world, width, height);
		TransformSystem::UpdateWorldTransforms(world.GetGameObjects());

		TransformComponent* cameraTransform = world.GetTransform(world.GetActiveCameraId());
		if (cameraTransform)
		{
			CameraSystem::Update(world.GetActiveCamera(), *cameraTransform);
		}
	}
}

/// <summary>
/// BattleScene が保持する World を取得する。
/// </summary>
/// <returns>変更可能な World。</returns>
World& BattleScene::GetWorld()
{
	return world;
}

/// <summary>
/// BattleScene が保持する World を読み取り専用で取得する。
/// </summary>
/// <returns>読み取り専用の World。</returns>
const World& BattleScene::GetWorld() const
{
	return world;
}

/// <summary>
/// 両者の決定が揃うまで結果画面を維持し、採用された操作で再戦または遷移する。
/// </summary>
void BattleScene::RunResultMenu()
{
	if (resultMenu.choice != BattleResultChoice::None)
	{
		return;
	}

	BattleResultSystem::UpdateMenu(setupData, resultMenu);
	switch (resultMenu.choice)
	{
	case BattleResultChoice::Rematch:
		RequestRematch();
		break;
	case BattleResultChoice::CharacterSelect:
		SceneManager::GetInstance().RequestChangeScene(std::make_unique<BattleSetupScene>(width, height, setupData));
		break;
	case BattleResultChoice::Title:
		SceneManager::GetInstance().RequestChangeScene(std::make_unique<TitleScene>(width, height));
		break;
	case BattleResultChoice::None:
		break;
	}
}

/// <summary>再戦を予約し、初期化前の暗転を開始する。</summary>
void BattleScene::RequestRematch()
{
	resultMenu.choice = BattleResultChoice::Rematch;
	SoundManager::GetInstance().StopBGM();
	FadeManager::GetInstance().Start(0, 1, roundTiming.fadeOutFrames);
}

/// <summary>再戦の暗転が完了したら対戦を初期化し、暗転明けまで対戦BGMを待たせる。</summary>
void BattleScene::RunRematchFadeOut()
{
	if (!FadeManager::GetInstance().IsFinished())
	{
		return;
	}

	Input::InputSystem::SetActionMap(Input::InputActionMapId::Gameplay);
	round = {};
	visibleRoundPoints = {};
	resultMenu = {};
	rematchFadeIn = true;
	BuildRoundWorld();
}

#if defined(_DEBUG)
/// <summary>
/// Debug 用 SceneView のカメラ、操作状態、RenderTexture を初期化する。
/// </summary>
void BattleScene::InitializeDebugSceneView()
{
	debugSceneCameraTransform = TransformComponent{};
	debugSceneCamera = CameraComponent{};
	debugSceneCameraControlState = DebugCameraControlState{};

	TransformSystem::SetLocalPosition(debugSceneCameraTransform, Vector3(0.0f, 8.0f, -20.0f));
	TransformSystem::SetLocalEulerRotationDegrees(debugSceneCameraTransform, Vector3(10.0f, 0.0f, 0.0f));
	TransformSystem::SetLocalScale(debugSceneCameraTransform, Vector3::One);
	TransformSystem::UpdateWorldTransform(debugSceneCameraTransform);

	const float aspectRatio = static_cast<float>(sceneViewWidth) / static_cast<float>(sceneViewHeight);
	CameraSystem::SetPerspective(debugSceneCamera, 45.0f, aspectRatio, 0.1f, 1000.0f);
	CameraSystem::Update(debugSceneCamera, debugSceneCameraTransform);

	const HRESULT hr = Renderer::CreateRenderTexture(sceneViewRenderTexture, sceneViewWidth, sceneViewHeight);
	if (FAILED(hr))
	{
		DebugLog("[SceneView] RenderTexture creation failed. hr=", static_cast<long>(hr));
	}
}

/// <summary>
/// SceneView 上にマウスがある時だけ、Debug 用カメラ操作と行列更新を行う。
/// </summary>
void BattleScene::UpdateDebugSceneViewCamera()
{
	DebugCameraControlSystem::Update(
		debugSceneCameraTransform,
		debugSceneCameraControlState,
		sceneViewHovered);

	TransformSystem::UpdateWorldTransform(debugSceneCameraTransform);
	CameraSystem::Update(debugSceneCamera, debugSceneCameraTransform);
}

/// <summary>
/// Debug 用カメラで World を RenderTexture に描画し、ImGui の SceneView に表示する。
/// </summary>
/// <param name="renderer">SceneView 描画に使用する Renderer。</param>
void BattleScene::DrawDebugSceneView(Renderer& renderer)
{
	if (!sceneViewRenderTexture.shaderResourceView)
	{
		sceneViewHovered = false;
		return;
	}

	const float clearColor[4] = { 0.05f, 0.05f, 0.08f, 1.0f };
	Renderer::BeginRenderTexture(sceneViewRenderTexture, clearColor);
	DrawWorldWithCamera(renderer, debugSceneCamera);
	Renderer::RestoreBackBuffer();

	sceneViewHovered = DebugImGuiSystem::DrawSceneView(
		sceneViewRenderTexture.shaderResourceView,
		sceneViewRenderTexture.width,
		sceneViewRenderTexture.height);
}

/// <summary>
/// Debug 表示が有効な時だけ、Player の PushBox / HurtBox / AttackBox を半透明 AABB で描画する。
/// </summary>
/// <param name="renderer">HitBox 描画に使用する Renderer。</param>
void BattleScene::DrawDebugHitBoxes(Renderer& renderer)
{
	if (!DebugImGuiSystem::ShouldDrawHitBoxes())
	{
		return;
	}

	constexpr float DebugBoxDepth = 0.08f;
	const Color pushBoxColor(1.0f, 1.0f, 1.0f, 0.28f);
	const Color hurtBoxColor(0.0f, 1.0f, 0.2f, 0.28f);
	const Color invincibleHurtBoxColor(1.0f, 0.9f, 0.0f, 0.30f);
	const Color attackBoxColor(1.0f, 0.0f, 0.0f, 0.32f);

	auto drawRect = [&renderer](const Vector3& basePosition, const HitBoxRect2D& rect, FacingDirection facingDirection, const Color& color)
	{
		if (!rect.enabled || rect.size.x <= 0.0f || rect.size.y <= 0.0f)
		{
			return;
		}

		const float facingSign = facingDirection == FacingDirection::Right ? 1.0f : -1.0f;
		const Vector3 center(
			basePosition.x + rect.offset.x * facingSign,
			basePosition.y + rect.offset.y,
			basePosition.z);

		const Matrix boxWorld =
			Matrix::CreateScale(rect.size.x * 0.5f, rect.size.y * 0.5f, DebugBoxDepth * 0.5f)
			* Matrix::CreateTranslation(center);
		renderer.DrawDebugBox(boxWorld, color);
	};

	auto findAssignedAttack = [](const CharacterAttackDataComponent& attackData, const std::string& slotId) -> const CharacterAssignedAttackData*
	{
		for (const CharacterAssignedAttackData& assignedAttack : attackData.attacks)
		{
			if (assignedAttack.slotId == slotId)
			{
				return &assignedAttack;
			}
		}

		return nullptr;
	};

	for (GameObject& object : world.GetGameObjects())
	{
		if (object.tag != GameObjectTag::Player)
		{
			continue;
		}

		const TransformComponent* transform = world.GetTransform(object.id);
		const StateComponent* state = world.GetComponent<StateComponent>(object.id);
		const HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(object.id);
		if (!transform || !state || !hitBox)
		{
			continue;
		}

		const Vector3 basePosition = TransformSystem::GetWorldPosition(*transform);
		const Color& currentHurtBoxColor = state->isInvincible ? invincibleHurtBoxColor : hurtBoxColor;
		drawRect(basePosition, hitBox->hurtBox, state->facingDirection, currentHurtBoxColor);
		drawRect(basePosition, hitBox->pushBox, state->facingDirection, pushBoxColor);

		if (state->currentActionState == PlayerActionState::ThrowStartup)
		{
			const auto* throwData = world.GetCommonThrow();
			if (throwData && IsAttackFrameActive(throwData->frame, state->actionFrame))
			{
				for (const auto& box : throwData->hitboxes)
				{
					drawRect(basePosition, {box.offset, box.size, true}, state->facingDirection, Color(1, 0.6f, 0, 0.6f));
				}
			}
			continue;
		}

		const bool isAttackState = state->currentActionState == PlayerActionState::GroundAttack
			|| state->currentActionState == PlayerActionState::AirAttack;
		if (!isAttackState || hitBox->currentAttack.slotId.empty())
		{
			continue;
		}

		const CharacterAttackDataComponent* characterAttackData = world.GetComponent<CharacterAttackDataComponent>(object.id);
		if (!characterAttackData)
		{
			continue;
		}

		const CharacterAssignedAttackData* assignedAttack = findAssignedAttack(*characterAttackData, hitBox->currentAttack.slotId);
		if (!assignedAttack)
		{
			continue;
		}

		if (!IsAttackFrameActive(assignedAttack->attack.frame, state->actionFrame))
		{
			continue;
		}

		for (const AttackHitboxData& attackHitbox : assignedAttack->attack.hitboxes)
		{
			if (attackHitbox.size.x <= 0.0f || attackHitbox.size.y <= 0.0f)
			{
				continue;
			}

			HitBoxRect2D attackRect;
			attackRect.offset = attackHitbox.offset;
			attackRect.size = attackHitbox.size;
			drawRect(basePosition, attackRect, state->facingDirection, attackBoxColor);
		}
	}
}
#endif
