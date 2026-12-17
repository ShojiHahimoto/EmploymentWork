#include "System/SpawnDestroySystem.h"

#include "Component/CharacterAttackDataComponent.h"
#include "Component/CharacterParameterComponent.h"
#include "Component/CommandBufferComponent.h"
#include "Component/EffectComponent.h"
#include "Component/HitBoxComponent.h"
#include "Component/HealthComponent.h"
#include "Component/InputHistoryComponent.h"
#include "Component/ModelComponent.h"
#include "Resource/ModelResource.h"
#include "Component/MotionPlayerComponent.h"
#include "Component/SkeletonPoseComponent.h"
#include "Component/StateComponent.h"
#include "Component/VelocityComponent.h"
#include "Data/BattleSetupData.h"
#include "Data/CharacterDataLoader.h"
#include "Data/EffectDataLoader.h"
#include "System/TransformSystem.h"
#include "Core/World.h"

using namespace DirectX::SimpleMath;

namespace
{
	/// <summary>
	/// デバッグ用 Player が共通して持つ Component を追加する。
	/// </summary>
	/// <param name="world">Component を追加する World。</param>
	/// <param name="objectId">初期化対象の Player GameObject ID。</param>
	/// <param name="request">Spawn 時の位置と回転を持つリクエスト。</param>
	/// <param name="initialFacingDirection">初期の対面方向。</param>
	void InitializeDebugPlayer(
		World& world,
		GameObjectId objectId,
		const SpawnRequest& request,
		FacingDirection initialFacingDirection)
	{
		if (GameObject* object = world.GetGameObject(objectId))
		{
			object->tag = GameObjectTag::Player;
		}

		// 準備済みデータを優先し、未準備なら指定フォルダまたは既定枠から読み込む。
		const std::string characterFolderPath = request.characterFolderPath.empty()
			? BattleSetup::BuildCharacterFolderPath(0)
			: request.characterFolderPath;

		CharacterData fallbackCharacter;
		if (!request.preparedCharacter)
		{
			CharacterDataLoader::LoadCharacterData(characterFolderPath, fallbackCharacter);
		}

		const CharacterData &characterData = request.preparedCharacter ? *request.preparedCharacter : fallbackCharacter;

		// 出現座標と向き、キャラクターデータに設定されたモデル倍率を反映する。
		TransformComponent* transform = world.GetTransform(objectId);
		if (transform)
		{
			TransformSystem::SetLocalPosition(*transform, request.position);
			TransformSystem::SetLocalEulerRotationDegrees(
				*transform,
				initialFacingDirection == FacingDirection::Right
					? Vector3(0.0f, -90.0f, 0.0f)
					: Vector3(0.0f, 90.0f, 0.0f));
			TransformSystem::SetLocalScale(*transform, characterData.parameter.modelScale);
		}

		// 共有モデルを参照し、骨格とモーションプレイヤーを初期化する。
		ModelComponent model;
		model.resourceKey = PlayerModelKey;
		world.AddComponent<ModelComponent>(objectId, model);

		SkeletonPoseComponent skeletonPose;
		skeletonPose.enableDebugPose = false;
		world.AddComponent<SkeletonPoseComponent>(objectId, skeletonPose);

		MotionPlayerComponent motionPlayer;
		motionPlayer.playing = false;
		world.AddComponent<MotionPlayerComponent>(objectId, motionPlayer);

		// 移動・対面方向・基本性能を設定し、体力は最大値で開始する。
		world.AddComponent<VelocityComponent>(objectId);

		StateComponent state;
		state.facingDirection = initialFacingDirection;
		world.AddComponent<StateComponent>(objectId, state);

		CharacterParameterComponent characterParameter;
		characterParameter.parameter = characterData.parameter;
		world.AddComponent<CharacterParameterComponent>(objectId, characterParameter);

		HealthComponent health;
		health.maxHp = characterData.parameter.maxHp > 0 ? characterData.parameter.maxHp : 1;
		health.currentHp = health.maxHp;
		health.damageGroupStartHp = health.currentHp;
		world.AddComponent<HealthComponent>(objectId, health);

		// 割り当て技と押し合い・被弾判定を、対戦中に参照するコンポーネントへ移す。
		CharacterAttackDataComponent characterAttackData;
		characterAttackData.attacks = characterData.attacks;
		characterAttackData.throws = characterData.throws;
		world.AddComponent<CharacterAttackDataComponent>(objectId, characterAttackData);

		HitBoxComponent hitBox;
		hitBox.pushBox.offset = characterData.parameter.pushBox.offset;
		hitBox.pushBox.size = characterData.parameter.pushBox.size;
		hitBox.hurtBox.offset = characterData.parameter.hurtBox.offset;
		hitBox.hurtBox.size = characterData.parameter.hurtBox.size;
		world.AddComponent<HitBoxComponent>(objectId, hitBox);

		// 新しい個体は空の入力履歴と先行入力バッファから始める。
		world.AddComponent<InputHistoryComponent>(objectId);
		world.AddComponent<CommandBufferComponent>(objectId);
	}
}

void SpawnDestroySystem::Update(World& world)
{
	// 既存オブジェクトの削除を済ませてから、本体、エフェクトの順に生成する。
	ApplyDestroyRequests(world);
	ApplySpawnRequests(world);
	ApplyEffectSpawnRequests(world);
}

void SpawnDestroySystem::ApplySpawnRequests(World& world)
{
	// 受け取った要求を種別ごとに処理し、生成したプレイヤーを対応する対戦枠へ登録する。
	const std::vector<SpawnRequest> spawnRequests = world.GetSpawnRequests();

	for (const SpawnRequest& request : spawnRequests)
	{
		switch (request.type)
		{
		case SpawnType::Debugman:
		{
			const GameObjectId objectId = world.CreateTransform(request.name);
			TransformComponent* transform = world.GetTransform(objectId);
			if (transform)
			{
				TransformSystem::SetLocalPosition(*transform, request.position);
				TransformSystem::SetLocalEulerRotationDegrees(*transform, request.rotationDegrees);
				TransformSystem::SetLocalScale(*transform, Vector3(0.05f, 0.05f, 0.05f));
			}

			ModelComponent model;
			model.resourceKey = "Debugman";
			world.AddComponent<ModelComponent>(objectId, model);

			SkeletonPoseComponent skeletonPose;
			skeletonPose.enableDebugPose = false;
			world.AddComponent<SkeletonPoseComponent>(objectId, skeletonPose);

			MotionPlayerComponent motionPlayer;
			motionPlayer.motionDataId = "debug_right_arm_wave";
			motionPlayer.looping = true;
			motionPlayer.playing = true;
			world.AddComponent<MotionPlayerComponent>(objectId, motionPlayer);
			break;
		}
		case SpawnType::DebugPlayer:
		{
			const GameObjectId objectId = world.CreateTransform(request.name);
			InitializeDebugPlayer(world, objectId, request, FacingDirection::Right);
			world.SetBattlePlayerId(0, objectId);
			break;
		}
		case SpawnType::DebugPlayer2:
		{
			const GameObjectId objectId = world.CreateTransform(request.name);
			InitializeDebugPlayer(world, objectId, request, FacingDirection::Left);
			world.SetBattlePlayerId(1, objectId);
			break;
		}
		case SpawnType::DebugCube:
		default:
		{
			const GameObjectId objectId = world.CreateTransform(request.name);
			TransformComponent* transform = world.GetTransform(objectId);
			if (transform)
			{
				TransformSystem::SetLocalPosition(*transform, request.position);
				TransformSystem::SetLocalEulerRotationDegrees(*transform, request.rotationDegrees);
				TransformSystem::SetLocalScale(*transform, Vector3::One);
			}
			break;
		}
		}
	}

	// 今回の要求を消費済みにし、次の更新で再生成しないようにする。
	world.ClearSpawnRequests();
}

void SpawnDestroySystem::ApplyEffectSpawnRequests(World& world)
{
	// 定義を取得できた要求だけをエフェクトオブジェクトにする。
	const std::vector<EffectSpawnRequest> effectSpawnRequests = world.GetEffectSpawnRequests();

	for (const EffectSpawnRequest& request : effectSpawnRequests)
	{
		const EffectData* effectData = EffectDataManager::GetEffectData(request.effectDataId);
		if (!effectData)
		{
			continue;
		}

		const GameObjectId objectId = world.CreateTransform("Effect:" + effectData->displayName);
		if (GameObject* object = world.GetGameObject(objectId))
		{
			object->tag = GameObjectTag::Effect;
		}

		TransformComponent* transform = world.GetTransform(objectId);
		if (transform)
		{
			TransformSystem::SetLocalPosition(*transform, request.position);
			TransformSystem::SetLocalScale(*transform, Vector3::One);
		}

		// 生成座標・左右の符号・追従情報を記録し、各エミッターを未発生に揃える。
		EffectComponent effect;
		effect.effectData = *effectData;
		effect.facingSign = request.facingSign >= 0.0f ? 1.0f : -1.0f;
		effect.spawnWorldPosition = request.position;
		effect.followTargetId = request.followTargetId;
		effect.followTarget = request.followTarget;
		effect.emittedEmitters.assign(effect.effectData.emitters.size(), false);
		world.AddComponent<EffectComponent>(objectId, effect);
	}

	world.ClearEffectSpawnRequests();
}

void SpawnDestroySystem::ApplyDestroyRequests(World& world)
{
	// 削除要求の控えを順に処理し、オブジェクトと子孫の破棄をWorldへ委ねる。
	const std::vector<DestroyRequest> destroyRequests = world.GetDestroyRequests();

	for (const DestroyRequest& request : destroyRequests)
	{
		world.DestroyGameObjectImmediate(request.targetId);
	}

	world.ClearDestroyRequests();
}
