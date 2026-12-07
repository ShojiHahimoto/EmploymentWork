#include "Core/World.h"

#include <algorithm>

GameObjectId World::CreateGameObject()
{
	return CreateGameObject("GameObject");
}

GameObjectId World::CreateGameObject(const std::string& name)
{
	const GameObjectId objectId = nextObjectId++;

	GameObject object;
	object.id = objectId;
	object.name = name;
	gameObjects.push_back(std::move(object));

	return objectId;
}

GameObjectId World::CreateTransform()
{
	return CreateTransform("GameObject");
}

GameObjectId World::CreateTransform(const std::string& name)
{
	const GameObjectId objectId = CreateGameObject(name);
	AddComponent<TransformComponent>(objectId);
	return objectId;
}

void World::Clear()
{
	// 投げの登録データとワールド所有オブジェクトを解放する。
	commonThrow.reset();
	throwPair = {};
	throwSlots.clear();
	gameObjects.clear();

	// 未処理の要求とフレーム内の判定結果を消去する。
	spawnRequests.clear();
	destroyRequests.clear();
	effectSpawnRequests.clear();
	hitCollisionResults.clear();
	hitReactionRequests.clear();

	// 対戦枠、カメラ、決着と停止状態を初期値へ戻す。
	battlePlayerIds.fill(INVALID_GAME_OBJECT_ID);
	battleResult = BattleResult::None;
	hitStopState = {};
	nextObjectId = 1;
	activeCameraId = INVALID_GAME_OBJECT_ID;
}

void World::SetCommonThrow(std::shared_ptr<const ThrowData> data)
{
	commonThrow = std::move(data);
}

const ThrowData* World::GetCommonThrow() const
{
	return commonThrow.get();
}

std::vector<GameObject>& World::GetGameObjects()
{
	return gameObjects;
}

const std::vector<GameObject>& World::GetGameObjects() const
{
	return gameObjects;
}

GameObject* World::GetGameObject(GameObjectId objectId)
{
	for (GameObject& object : gameObjects)
	{
		if (object.id == objectId)
		{
			return &object;
		}
	}

	return nullptr;
}

const GameObject* World::GetGameObject(GameObjectId objectId) const
{
	for (const GameObject& object : gameObjects)
	{
		if (object.id == objectId)
		{
			return &object;
		}
	}

	return nullptr;
}

TransformComponent* World::GetTransform(GameObjectId objectId)
{
	return GetComponent<TransformComponent>(objectId);
}

const TransformComponent* World::GetTransform(GameObjectId objectId) const
{
	return GetComponent<TransformComponent>(objectId);
}

void World::SetActiveCamera(GameObjectId cameraId, const CameraComponent& camera)
{
	activeCameraId = cameraId;
	AddComponent<CameraComponent>(cameraId, camera);
}

GameObjectId World::GetActiveCameraId() const
{
	return activeCameraId;
}

CameraComponent& World::GetActiveCamera()
{
	CameraComponent* camera = GetComponent<CameraComponent>(activeCameraId);
	assert(camera != nullptr);
	return *camera;
}

const CameraComponent& World::GetActiveCamera() const
{
	const CameraComponent* camera = GetComponent<CameraComponent>(activeCameraId);
	assert(camera != nullptr);
	return *camera;
}

bool World::HasActiveCamera() const
{
	return activeCameraId != INVALID_GAME_OBJECT_ID
		&& GetGameObject(activeCameraId) != nullptr
		&& HasComponent<TransformComponent>(activeCameraId)
		&& HasComponent<CameraComponent>(activeCameraId);
}

void World::RequestSpawn(
	SpawnType type,
	const std::string& name,
	const DirectX::SimpleMath::Vector3& position,
	const DirectX::SimpleMath::Vector3& rotationDegrees,
	const std::string& characterFolderPath,
	std::shared_ptr<const CharacterData> preparedCharacter)
{
	SpawnRequest request;
	request.type = type;
	request.name = name.empty() ? "GameObject" : name;
	request.position = position;
	request.rotationDegrees = rotationDegrees;
	request.characterFolderPath = characterFolderPath;
	request.preparedCharacter = std::move(preparedCharacter);
	spawnRequests.push_back(std::move(request));
}

void World::RequestDestroy(GameObjectId objectId)
{
	if (objectId == INVALID_GAME_OBJECT_ID)
	{
		return;
	}

	DestroyRequest request;
	request.targetId = objectId;
	destroyRequests.push_back(request);
}

void World::RequestEffectSpawn(
	const std::string& effectDataId,
	const DirectX::SimpleMath::Vector3& position,
	float facingSign,
	GameObjectId followTargetId,
	bool followTarget)
{
	if (effectDataId.empty())
	{
		return;
	}

	EffectSpawnRequest request;
	request.effectDataId = effectDataId;
	request.position = position;
	request.facingSign = facingSign >= 0.0f ? 1.0f : -1.0f;
	request.followTargetId = followTargetId;
	request.followTarget = followTarget;
	effectSpawnRequests.push_back(request);
}

const std::vector<SpawnRequest>& World::GetSpawnRequests() const
{
	return spawnRequests;
}

const std::vector<DestroyRequest>& World::GetDestroyRequests() const
{
	return destroyRequests;
}

const std::vector<EffectSpawnRequest>& World::GetEffectSpawnRequests() const
{
	return effectSpawnRequests;
}

void World::ClearSpawnRequests()
{
	spawnRequests.clear();
}

void World::ClearDestroyRequests()
{
	destroyRequests.clear();
}

void World::ClearEffectSpawnRequests()
{
	effectSpawnRequests.clear();
}

void World::AddHitCollisionResult(const HitCollisionResult& result)
{
	hitCollisionResults.push_back(result);
}

const std::vector<HitCollisionResult>& World::GetHitCollisionResults() const
{
	return hitCollisionResults;
}

void World::ClearHitCollisionResults()
{
	hitCollisionResults.clear();
}

void World::AddHitReactionRequest(const HitReactionRequest& request)
{
	hitReactionRequests.push_back(request);
}

const std::vector<HitReactionRequest>& World::GetHitReactionRequests() const
{
	return hitReactionRequests;
}

void World::ClearHitReactionRequests()
{
	hitReactionRequests.clear();
}

void World::SetBattlePlayerId(int playerIndex, GameObjectId objectId)
{
	if (playerIndex < 0 || playerIndex >= BattlePlayerCount)
	{
		return;
	}

	battlePlayerIds[static_cast<size_t>(playerIndex)] = objectId;
}

GameObjectId World::GetBattlePlayerId(int playerIndex) const
{
	if (playerIndex < 0 || playerIndex >= BattlePlayerCount)
	{
		return INVALID_GAME_OBJECT_ID;
	}

	return battlePlayerIds[static_cast<size_t>(playerIndex)];
}

GameObjectId World::GetOpponentBattlePlayerId(GameObjectId objectId) const
{
	if (objectId == INVALID_GAME_OBJECT_ID)
	{
		return INVALID_GAME_OBJECT_ID;
	}

	if (battlePlayerIds[0] == objectId)
	{
		return battlePlayerIds[1];
	}

	if (battlePlayerIds[1] == objectId)
	{
		return battlePlayerIds[0];
	}

	return INVALID_GAME_OBJECT_ID;
}

void World::SetBattleResult(BattleResult result)
{
	battleResult = result;
}

BattleResult World::GetBattleResult() const
{
	return battleResult;
}

bool World::HasBattleResult() const
{
	return battleResult != BattleResult::None;
}

void World::ClearBattleResult()
{
	battleResult = BattleResult::None;
}

void World::RequestHitStop(HitStopLevel level, int frames)
{
	if (level == HitStopLevel::None || frames <= 0)
	{
		return;
	}

	// 同一フレームで複数ヒットした場合は、長いヒットストップを優先して残す。
	if (frames >= hitStopState.remainingFrames)
	{
		hitStopState.level = level;
		hitStopState.remainingFrames = frames;
	}
}

void World::AdvanceHitStopFrame()
{
	// 残り時間を一つ減らし、終了時は停止の強さも初期値へ戻す。
	if (hitStopState.remainingFrames <= 0)
	{
		hitStopState = {};
		return;
	}

	--hitStopState.remainingFrames;
	if (hitStopState.remainingFrames <= 0)
	{
		hitStopState = {};
	}
}

bool World::IsHitStopActive() const
{
	return hitStopState.remainingFrames > 0;
}

const HitStopState& World::GetHitStopState() const
{
	return hitStopState;
}

void World::ClearHitStop()
{
	hitStopState = {};
}

void World::DestroyGameObjectImmediate(GameObjectId objectId)
{
	if (objectId == INVALID_GAME_OBJECT_ID)
	{
		return;
	}

	// 対象とその子孫のIDを、配列を変更する前に集める。
	std::vector<GameObjectId> destroyIds;
	CollectDestroyIdsRecursive(objectId, destroyIds);
	if (destroyIds.empty())
	{
		return;
	}

	// 削除されるカメラやプレイヤーへの参照を無効化する。
	if (ContainsObjectId(destroyIds, activeCameraId))
	{
		activeCameraId = INVALID_GAME_OBJECT_ID;
	}

	for (GameObjectId& battlePlayerId : battlePlayerIds)
	{
		if (ContainsObjectId(destroyIds, battlePlayerId))
		{
			battlePlayerId = INVALID_GAME_OBJECT_ID;
		}
	}

	// 削除対象を指している、生存オブジェクト側の親子参照を取り除く。
	for (GameObject& object : gameObjects)
	{
		if (ContainsObjectId(destroyIds, object.id))
		{
			continue;
		}

		TransformComponent* transform = GetComponent<TransformComponent>(object.id);
		if (!transform)
		{
			continue;
		}

		if (ContainsObjectId(destroyIds, transform->parentId))
		{
			transform->parentId = INVALID_GAME_OBJECT_ID;
			transform->dirty = true;
		}

		transform->childIds.erase(
			std::remove_if(
				transform->childIds.begin(),
				transform->childIds.end(),
				[this, &destroyIds](GameObjectId childId)
				{
					return ContainsObjectId(destroyIds, childId);
				}),
			transform->childIds.end());
	}

	// 参照を整理した後で、対象のオブジェクトとコンポーネントを解放する。
	gameObjects.erase(
		std::remove_if(
			gameObjects.begin(),
			gameObjects.end(),
			[this, &destroyIds](const GameObject& object)
			{
				return ContainsObjectId(destroyIds, object.id);
			}),
		gameObjects.end());
}

void World::CollectDestroyIdsRecursive(GameObjectId objectId, std::vector<GameObjectId>& destroyIds) const
{
	if (objectId == INVALID_GAME_OBJECT_ID || ContainsObjectId(destroyIds, objectId))
	{
		return;
	}

	const GameObject* object = GetGameObject(objectId);
	if (!object)
	{
		return;
	}

	destroyIds.push_back(objectId);

	const TransformComponent* transform = GetComponent<TransformComponent>(objectId);
	if (!transform)
	{
		return;
	}

	for (GameObjectId childId : transform->childIds)
	{
		CollectDestroyIdsRecursive(childId, destroyIds);
	}
}

bool World::ContainsObjectId(const std::vector<GameObjectId>& objectIds, GameObjectId objectId) const
{
	return std::find(objectIds.begin(), objectIds.end(), objectId) != objectIds.end();
}
