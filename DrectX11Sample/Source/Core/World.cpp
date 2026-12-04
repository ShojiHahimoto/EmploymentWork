#include "Core/World.h"

#include <algorithm>

/// <summary>
/// 既定名で GameObject を生成する。
/// </summary>
/// <returns>生成した GameObject の ID。</returns>
GameObjectId World::CreateGameObject()
{
	return CreateGameObject("GameObject");
}

/// <summary>
/// 指定名を持つ GameObject を World に追加する。
/// </summary>
/// <param name="name">生成する GameObject の表示名。</param>
/// <returns>生成した GameObject の ID。</returns>
GameObjectId World::CreateGameObject(const std::string& name)
{
	const GameObjectId objectId = nextObjectId++;

	GameObject object;
	object.id = objectId;
	object.name = name;
	gameObjects.push_back(std::move(object));

	return objectId;
}

/// <summary>
/// 既定名で GameObject を生成し、TransformComponent を追加する。
/// </summary>
/// <returns>生成した GameObject の ID。</returns>
GameObjectId World::CreateTransform()
{
	return CreateTransform("GameObject");
}

/// <summary>
/// 指定名の GameObject を生成し、TransformComponent を追加する。
/// </summary>
/// <param name="name">生成する GameObject の表示名。</param>
/// <returns>生成した GameObject の ID。</returns>
GameObjectId World::CreateTransform(const std::string& name)
{
	const GameObjectId objectId = CreateGameObject(name);
	AddComponent<TransformComponent>(objectId);
	return objectId;
}

/// <summary>
/// World が保持する GameObject、生成削除リクエスト、アクティブカメラ状態を破棄する。
/// </summary>
void World::Clear()
{
	commonThrow.reset();
	throwPair = {};
	throwSlots.clear();
	gameObjects.clear();
	spawnRequests.clear();
	destroyRequests.clear();
	effectSpawnRequests.clear();
	hitCollisionResults.clear();
	hitReactionRequests.clear();
	battlePlayerIds.fill(INVALID_GAME_OBJECT_ID);
	battleResult = BattleResult::None;
	hitStopState = {};
	nextObjectId = 1;
	activeCameraId = INVALID_GAME_OBJECT_ID;
}

/// <summary>ラウンドで共有する投げ設定を登録する。</summary>
/// <param name="data">ロード済みの共通投げ設定。</param>
void World::SetCommonThrow(std::shared_ptr<const ThrowData> data)
{
	commonThrow = std::move(data);
}

/// <summary>ラウンドで共有する投げ設定を取得する。</summary>
/// <returns>投げ設定。未登録の場合はnullptr。</returns>
const ThrowData* World::GetCommonThrow() const
{
	return commonThrow.get();
}

/// <summary>World が保持している GameObject 配列を取得する。</summary>
/// <returns>変更可能な GameObject 配列。</returns>
std::vector<GameObject>& World::GetGameObjects()
{
	return gameObjects;
}

/// <summary>
/// World が保持している GameObject 配列を読み取り専用で取得する。
/// </summary>
/// <returns>読み取り専用の GameObject 配列。</returns>
const std::vector<GameObject>& World::GetGameObjects() const
{
	return gameObjects;
}

/// <summary>
/// 指定 ID の GameObject を検索する。
/// </summary>
/// <param name="objectId">検索する GameObject の ID。</param>
/// <returns>見つかった GameObject。存在しない場合は nullptr。</returns>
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

/// <summary>
/// 指定 ID の GameObject を読み取り専用で検索する。
/// </summary>
/// <param name="objectId">検索する GameObject の ID。</param>
/// <returns>見つかった GameObject。存在しない場合は nullptr。</returns>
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

/// <summary>
/// 指定 GameObject の TransformComponent を取得する。
/// </summary>
/// <param name="objectId">TransformComponent を取得する GameObject の ID。</param>
/// <returns>TransformComponent。存在しない場合は nullptr。</returns>
TransformComponent* World::GetTransform(GameObjectId objectId)
{
	return GetComponent<TransformComponent>(objectId);
}

/// <summary>
/// 指定 GameObject の TransformComponent を読み取り専用で取得する。
/// </summary>
/// <param name="objectId">TransformComponent を取得する GameObject の ID。</param>
/// <returns>読み取り専用の TransformComponent。存在しない場合は nullptr。</returns>
const TransformComponent* World::GetTransform(GameObjectId objectId) const
{
	return GetComponent<TransformComponent>(objectId);
}

/// <summary>
/// 指定 GameObject を World のアクティブカメラとして登録する。
/// </summary>
/// <param name="cameraId">アクティブカメラにする GameObject の ID。</param>
/// <param name="camera">登録する CameraComponent の初期値。</param>
void World::SetActiveCamera(GameObjectId cameraId, const CameraComponent& camera)
{
	activeCameraId = cameraId;
	AddComponent<CameraComponent>(cameraId, camera);
}

/// <summary>
/// 現在のアクティブカメラ GameObject ID を取得する。
/// </summary>
/// <returns>アクティブカメラの ID。未設定の場合は INVALID_GAME_OBJECT_ID。</returns>
GameObjectId World::GetActiveCameraId() const
{
	return activeCameraId;
}

/// <summary>
/// アクティブカメラの CameraComponent を取得する。
/// </summary>
/// <returns>変更可能な CameraComponent。</returns>
CameraComponent& World::GetActiveCamera()
{
	CameraComponent* camera = GetComponent<CameraComponent>(activeCameraId);
	assert(camera != nullptr);
	return *camera;
}

/// <summary>
/// アクティブカメラの CameraComponent を読み取り専用で取得する。
/// </summary>
/// <returns>読み取り専用の CameraComponent。</returns>
const CameraComponent& World::GetActiveCamera() const
{
	const CameraComponent* camera = GetComponent<CameraComponent>(activeCameraId);
	assert(camera != nullptr);
	return *camera;
}

/// <summary>
/// World が有効なアクティブカメラを持っているか確認する。
/// </summary>
/// <returns>カメラ GameObject、TransformComponent、CameraComponent が揃っていれば true。</returns>
bool World::HasActiveCamera() const
{
	return activeCameraId != INVALID_GAME_OBJECT_ID
		&& GetGameObject(activeCameraId) != nullptr
		&& HasComponent<TransformComponent>(activeCameraId)
		&& HasComponent<CameraComponent>(activeCameraId);
}

/// <summary>
/// フレーム終端で生成する GameObject のリクエストを追加する。
/// </summary>
/// <param name="type">生成する GameObject の種類。</param>
/// <param name="name">生成する GameObject の表示名。空の場合は既定名を使う。</param>
/// <param name="position">生成時のローカル座標。</param>
/// <param name="rotationDegrees">生成時のローカル回転角度。</param>
/// <param name="characterFolderPath">Player 生成時に読み込む CharacterData フォルダパス。</param>
/// <param name="preparedCharacter">ロード済みのキャラクターデータ。未指定の場合は既存の読込経路を使う。</param>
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

/// <summary>
/// フレーム終端で削除する GameObject のリクエストを追加する。
/// </summary>
/// <param name="objectId">削除対象の GameObject ID。</param>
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

/// <summary>
/// フレーム終端で生成するエフェクト GameObject のリクエストを追加する。
/// </summary>
/// <param name="effectDataId">読み込む EffectData ID。</param>
/// <param name="position">エフェクトを発生させるワールド座標。</param>
/// <param name="facingSign">右向きなら +1、左向きなら -1。横方向の反転に使う。</param>
/// <param name="followTargetId">追従させる対象 GameObject ID。現段階では予約値。</param>
/// <param name="followTarget">追従エフェクトとして扱う場合は true。</param>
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

/// <summary>
/// 蓄積されている生成リクエストを取得する。
/// </summary>
/// <returns>読み取り専用の生成リクエスト配列。</returns>
const std::vector<SpawnRequest>& World::GetSpawnRequests() const
{
	return spawnRequests;
}

/// <summary>
/// 蓄積されている削除リクエストを取得する。
/// </summary>
/// <returns>読み取り専用の削除リクエスト配列。</returns>
const std::vector<DestroyRequest>& World::GetDestroyRequests() const
{
	return destroyRequests;
}

/// <summary>
/// 蓄積されているエフェクト生成リクエストを取得する。
/// </summary>
/// <returns>読み取り専用のエフェクト生成リクエスト配列。</returns>
const std::vector<EffectSpawnRequest>& World::GetEffectSpawnRequests() const
{
	return effectSpawnRequests;
}

/// <summary>
/// 生成リクエストをすべて破棄する。
/// </summary>
void World::ClearSpawnRequests()
{
	spawnRequests.clear();
}

/// <summary>
/// 削除リクエストをすべて破棄する。
/// </summary>
void World::ClearDestroyRequests()
{
	destroyRequests.clear();
}

/// <summary>
/// エフェクト生成リクエストをすべて破棄する。
/// </summary>
void World::ClearEffectSpawnRequests()
{
	effectSpawnRequests.clear();
}

/// <summary>
/// HitCollisionSystem が収集した攻撃ヒット結果を追加する。
/// </summary>
/// <param name="result">HitResolveSystem で確定処理するヒット結果。</param>
void World::AddHitCollisionResult(const HitCollisionResult& result)
{
	hitCollisionResults.push_back(result);
}

/// <summary>
/// 蓄積されている攻撃ヒット結果を取得する。
/// </summary>
/// <returns>読み取り専用の攻撃ヒット結果配列。</returns>
const std::vector<HitCollisionResult>& World::GetHitCollisionResults() const
{
	return hitCollisionResults;
}

/// <summary>
/// 攻撃ヒット結果をすべて破棄する。
/// </summary>
void World::ClearHitCollisionResults()
{
	hitCollisionResults.clear();
}

/// <summary>
/// HitResolveSystem が確定した被弾反応リクエストを追加する。
/// </summary>
/// <param name="request">HitReactionSystem で処理する被弾反応リクエスト。</param>
void World::AddHitReactionRequest(const HitReactionRequest& request)
{
	hitReactionRequests.push_back(request);
}

/// <summary>
/// 蓄積されている被弾反応リクエストを取得する。
/// </summary>
/// <returns>読み取り専用の被弾反応リクエスト配列。</returns>
const std::vector<HitReactionRequest>& World::GetHitReactionRequests() const
{
	return hitReactionRequests;
}

/// <summary>
/// 被弾反応リクエストをすべて破棄する。
/// </summary>
void World::ClearHitReactionRequests()
{
	hitReactionRequests.clear();
}

/// <summary>
/// バトル用 Player の GameObject ID を指定スロットへ登録する。
/// </summary>
/// <param name="playerIndex">登録する Player 番号。現段階では 0 / 1 を使う。</param>
/// <param name="objectId">登録する Player GameObject ID。</param>
void World::SetBattlePlayerId(int playerIndex, GameObjectId objectId)
{
	if (playerIndex < 0 || playerIndex >= BattlePlayerCount)
	{
		return;
	}

	battlePlayerIds[static_cast<size_t>(playerIndex)] = objectId;
}

/// <summary>
/// 指定スロットのバトル用 Player GameObject ID を取得する。
/// </summary>
/// <param name="playerIndex">取得する Player 番号。</param>
/// <returns>登録済み Player GameObject ID。未登録の場合は INVALID_GAME_OBJECT_ID。</returns>
GameObjectId World::GetBattlePlayerId(int playerIndex) const
{
	if (playerIndex < 0 || playerIndex >= BattlePlayerCount)
	{
		return INVALID_GAME_OBJECT_ID;
	}

	return battlePlayerIds[static_cast<size_t>(playerIndex)];
}

/// <summary>
/// 指定 Player の相手側 Player GameObject ID を取得する。
/// </summary>
/// <param name="objectId">自分側の Player GameObject ID。</param>
/// <returns>相手側 Player GameObject ID。見つからない場合は INVALID_GAME_OBJECT_ID。</returns>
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

/// <summary>
/// BattleScene の勝敗結果を World に記録する。
/// </summary>
/// <param name="result">確定した勝敗結果。</param>
void World::SetBattleResult(BattleResult result)
{
	battleResult = result;
}

/// <summary>
/// 現在記録されている BattleScene の勝敗結果を取得する。
/// </summary>
/// <returns>勝敗結果。未決着の場合は BattleResult::None。</returns>
BattleResult World::GetBattleResult() const
{
	return battleResult;
}

/// <summary>
/// BattleScene の勝敗結果が確定しているか確認する。
/// </summary>
/// <returns>勝敗結果が None 以外なら true。</returns>
bool World::HasBattleResult() const
{
	return battleResult != BattleResult::None;
}

/// <summary>
/// BattleScene の勝敗結果を未決着状態へ戻す。
/// </summary>
void World::ClearBattleResult()
{
	battleResult = BattleResult::None;
}

/// <summary>
/// ヒット/ガード/相打ち確定後、対戦オブジェクトを止めるヒットストップを予約する。
/// </summary>
/// <param name="level">今回発生させるヒットストップの段階。</param>
/// <param name="frames">停止させるフレーム数。</param>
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

/// <summary>
/// 現在発生中のヒットストップを 1 フレーム進める。
/// </summary>
void World::AdvanceHitStopFrame()
{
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

/// <summary>
/// 対戦オブジェクトを止めるヒットストップ中か確認する。
/// </summary>
/// <returns>残りヒットストップフレームがあれば true。</returns>
bool World::IsHitStopActive() const
{
	return hitStopState.remainingFrames > 0;
}

/// <summary>
/// 現在のヒットストップ状態を取得する。
/// </summary>
/// <returns>ヒットストップの残りフレーム数と段階。</returns>
const HitStopState& World::GetHitStopState() const
{
	return hitStopState;
}

/// <summary>
/// Scene 終了やリセット時にヒットストップ状態を破棄する。
/// </summary>
void World::ClearHitStop()
{
	hitStopState = {};
}

/// <summary>
/// 指定 GameObject とその子孫を、リクエストを介さず即時削除する。
/// </summary>
/// <param name="objectId">削除対象の GameObject ID。</param>
void World::DestroyGameObjectImmediate(GameObjectId objectId)
{
	if (objectId == INVALID_GAME_OBJECT_ID)
	{
		return;
	}

	std::vector<GameObjectId> destroyIds;
	CollectDestroyIdsRecursive(objectId, destroyIds);
	if (destroyIds.empty())
	{
		return;
	}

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

/// <summary>
/// 指定 GameObject と子孫の ID を、削除対象リストへ再帰的に追加する。
/// </summary>
/// <param name="objectId">起点となる GameObject の ID。</param>
/// <param name="destroyIds">削除対象 ID を蓄積する配列。</param>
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

/// <summary>
/// 指定 ID が ID 配列に含まれているか確認する。
/// </summary>
/// <param name="objectIds">検索対象の ID 配列。</param>
/// <param name="objectId">含まれているか確認する ID。</param>
/// <returns>配列に ID が含まれていれば true。</returns>
bool World::ContainsObjectId(const std::vector<GameObjectId>& objectIds, GameObjectId objectId) const
{
	return std::find(objectIds.begin(), objectIds.end(), objectId) != objectIds.end();
}
