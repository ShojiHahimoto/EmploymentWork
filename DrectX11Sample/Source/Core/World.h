#pragma once

#include "Component/CameraComponent.h"
#include "Component/TransformComponent.h"
#include "Core/GameObject.h"
#include "Data/AttackData.h"
#include "Data/ThrowData.h"

#include <array>
#include <cassert>
#include <memory>
#include <string>
#include <utility>
#include <unordered_map>
#include <vector>

enum class SpawnType
{
	DebugCube,
	Debugman,
	DebugPlayer,
	DebugPlayer2,
};

struct CharacterData;

enum class BattleResult
{
	None,
	Player1Win,
	Player2Win,
	Draw,
};

enum class HitStopLevel
{
	None,
	Guard,
	NormalAttack,
	SpecialAttack,
	Clash,
};

struct HitStopState
{
	int remainingFrames = 0;
	HitStopLevel level = HitStopLevel::None;
};

struct SpawnRequest
{
	SpawnType type = SpawnType::DebugCube;
	std::string name = "GameObject";
	DirectX::SimpleMath::Vector3 position = DirectX::SimpleMath::Vector3::Zero;
	DirectX::SimpleMath::Vector3 rotationDegrees = DirectX::SimpleMath::Vector3::Zero;
	std::string characterFolderPath;
	std::shared_ptr<const CharacterData> preparedCharacter;
};

struct DestroyRequest
{
	GameObjectId targetId = INVALID_GAME_OBJECT_ID;
};

struct EffectSpawnRequest
{
	std::string effectDataId;
	DirectX::SimpleMath::Vector3 position = DirectX::SimpleMath::Vector3::Zero;
	float facingSign = 1.0f;
	GameObjectId followTargetId = INVALID_GAME_OBJECT_ID;
	bool followTarget = false;
};

struct HitCollisionResult
{
	GameObjectId attackerId = INVALID_GAME_OBJECT_ID;
	GameObjectId defenderId = INVALID_GAME_OBJECT_ID;
	DirectX::SimpleMath::Vector3 hitPosition = DirectX::SimpleMath::Vector3::Zero;
	std::string attackSlotId;
	std::string attackDataId;
	std::string attackDisplayName;
	std::string hitSoundId;
	int damage = 10;
	int hitstunFrames = 30;
	int guardstunFrames = 30;
	AttackKind attackKind = AttackKind::Normal;
	AttackHeight attackHeight = AttackHeight::High;
	HitReactionType hitReactionType = HitReactionType::Normal;
	AttackUsableState attackUsableState = AttackUsableState::Ground;
	int hitboxIndex = -1;
	/// <summary>接触が打撃ではなく投げの場合はtrue。</summary>
	bool isThrow = false;
};

struct HitReactionRequest
{
	GameObjectId attackerId = INVALID_GAME_OBJECT_ID;
	GameObjectId defenderId = INVALID_GAME_OBJECT_ID;
	HitReactionType hitReactionType = HitReactionType::Normal;
	AttackUsableState attackUsableState = AttackUsableState::Ground;
	bool guarded = false;
	bool defenderWasGrounded = true;
};

struct ThrowData;

enum class ThrowPhase
{
	/// <summary>処理中の投げがない。</summary>
	None,
	/// <summary>投げの接触が採用され、同フレームの投げ処理を待っている。</summary>
	Pending,
	/// <summary>両者を拘束し、被投げ側の抜け入力を受け付けている。</summary>
	TechWindow,
	/// <summary>抜け成立後、後退と抜けモーションを進めている。</summary>
	TechRecovery,
	/// <summary>投げ成立後の二体モーションを進めている。</summary>
	Executing
};

/// <summary>一組の投げを同期して進めるラウンド状態。</summary>
struct ThrowPairState
{
	/// <summary>始動側から引き継いだ成立スロットID。</summary>
	std::string slotId;
	/// <summary>成立時に選んだ投げ側モーションID。</summary>
	std::string attackerMotionId;
	/// <summary>成立時に選んだ被投げ側モーションID。</summary>
	std::string defenderMotionId;
	/// <summary>投げ側が左向きで成立し、両役の姿勢を鏡映する場合はtrue。</summary>
	bool mirrorPose = false;
	/// <summary>接触の採用から解放までの進行段階。</summary>
	ThrowPhase phase = ThrowPhase::None;
	/// <summary>採用された投げの攻撃側ID。</summary>
	GameObjectId attackerId = INVALID_GAME_OBJECT_ID;
	/// <summary>採用された投げの対象側ID。</summary>
	GameObjectId defenderId = INVALID_GAME_OBJECT_ID;
	/// <summary>受付を経由せず接触と同じフレームで抜ける場合はtrue。</summary>
	bool immediateTech = false;
	/// <summary>同時抜けとして両者に抜けた側のモーションを使う場合はtrue。</summary>
	bool mutualTech = false;
	/// <summary>現在の段階で経過したフレーム数。</summary>
	int frame = 0;
	/// <summary>受付または抜け演出に割り当てた総フレーム数。</summary>
	int duration = 0;
	/// <summary>抜け成立時点の投げ側の座標。</summary>
	DirectX::SimpleMath::Vector3 attackerStart;
	/// <summary>抜け成立時点の被投げ側の座標。</summary>
	DirectX::SimpleMath::Vector3 defenderStart;
	/// <summary>壁補正を反映した投げ側の後退先。</summary>
	DirectX::SimpleMath::Vector3 attackerEnd;
	/// <summary>壁補正を反映した被投げ側の後退先。</summary>
	DirectX::SimpleMath::Vector3 defenderEnd;
};

class World
{
public:
	static constexpr int BattlePlayerCount = 2;

	GameObjectId CreateGameObject();
	GameObjectId CreateGameObject(const std::string& name);

	// 既存コードとの接続用。GameObject を生成し、TransformComponent を追加する。
	GameObjectId CreateTransform();
	GameObjectId CreateTransform(const std::string& name);
	void Clear();
	void SetCommonThrow(std::shared_ptr<const ThrowData> data);
	const ThrowData* GetCommonThrow() const;
	/// <summary>現在進行している投げ一組の状態。</summary>
	ThrowPairState throwPair;
	/// <summary>ロード済みの成立スロットをIDで参照する。</summary>
	std::unordered_map<std::string, ThrowSlotData> throwSlots;

	std::vector<GameObject>& GetGameObjects();
	const std::vector<GameObject>& GetGameObjects() const;

	GameObject* GetGameObject(GameObjectId objectId);
	const GameObject* GetGameObject(GameObjectId objectId) const;

	template <class T>
	T& AddComponent(GameObjectId objectId);

	template <class T>
	T& AddComponent(GameObjectId objectId, const T& componentValue);

	template <class T>
	T* GetComponent(GameObjectId objectId);

	template <class T>
	const T* GetComponent(GameObjectId objectId) const;

	template <class T>
	bool HasComponent(GameObjectId objectId) const;

	TransformComponent* GetTransform(GameObjectId objectId);
	const TransformComponent* GetTransform(GameObjectId objectId) const;

	void SetActiveCamera(GameObjectId cameraId, const CameraComponent& camera);
	GameObjectId GetActiveCameraId() const;
	CameraComponent& GetActiveCamera();
	const CameraComponent& GetActiveCamera() const;
	bool HasActiveCamera() const;

	void RequestSpawn(
		SpawnType type,
		const std::string& name,
		const DirectX::SimpleMath::Vector3& position,
		const DirectX::SimpleMath::Vector3& rotationDegrees,
		const std::string& characterFolderPath = "",
		std::shared_ptr<const CharacterData> preparedCharacter = nullptr);
	void RequestDestroy(GameObjectId objectId);
	void RequestEffectSpawn(
		const std::string& effectDataId,
		const DirectX::SimpleMath::Vector3& position,
		float facingSign,
		GameObjectId followTargetId = INVALID_GAME_OBJECT_ID,
		bool followTarget = false);

	const std::vector<SpawnRequest>& GetSpawnRequests() const;
	const std::vector<DestroyRequest>& GetDestroyRequests() const;
	const std::vector<EffectSpawnRequest>& GetEffectSpawnRequests() const;
	void ClearSpawnRequests();
	void ClearDestroyRequests();
	void ClearEffectSpawnRequests();

	void AddHitCollisionResult(const HitCollisionResult& result);
	const std::vector<HitCollisionResult>& GetHitCollisionResults() const;
	void ClearHitCollisionResults();

	void AddHitReactionRequest(const HitReactionRequest& request);
	const std::vector<HitReactionRequest>& GetHitReactionRequests() const;
	void ClearHitReactionRequests();

	void SetBattlePlayerId(int playerIndex, GameObjectId objectId);
	GameObjectId GetBattlePlayerId(int playerIndex) const;
	GameObjectId GetOpponentBattlePlayerId(GameObjectId objectId) const;

	void SetBattleResult(BattleResult result);
	BattleResult GetBattleResult() const;
	bool HasBattleResult() const;
	void ClearBattleResult();

	void RequestHitStop(HitStopLevel level, int frames);
	void AdvanceHitStopFrame();
	bool IsHitStopActive() const;
	const HitStopState& GetHitStopState() const;
	void ClearHitStop();

	void DestroyGameObjectImmediate(GameObjectId objectId);

private:
	/// <summary>ラウンド内で両プレイヤーが参照する共通投げ設定。</summary>
	std::shared_ptr<const ThrowData> commonThrow;
	std::vector<GameObject> gameObjects;
	std::vector<SpawnRequest> spawnRequests;
	std::vector<DestroyRequest> destroyRequests;
	std::vector<EffectSpawnRequest> effectSpawnRequests;
	std::vector<HitCollisionResult> hitCollisionResults;
	std::vector<HitReactionRequest> hitReactionRequests;
	std::array<GameObjectId, BattlePlayerCount> battlePlayerIds = { INVALID_GAME_OBJECT_ID, INVALID_GAME_OBJECT_ID };
	BattleResult battleResult = BattleResult::None;
	HitStopState hitStopState;
	GameObjectId nextObjectId = 1;

	GameObjectId activeCameraId = INVALID_GAME_OBJECT_ID;

	void CollectDestroyIdsRecursive(GameObjectId objectId, std::vector<GameObjectId>& destroyIds) const;
	bool ContainsObjectId(const std::vector<GameObjectId>& objectIds, GameObjectId objectId) const;
};

/// <summary>
/// 指定 GameObject に Component を追加し、既に同じ型があれば既存 Component を返す。
/// </summary>
/// <param name="objectId">Component を追加する GameObject の ID。</param>
/// <returns>追加または取得した Component。</returns>
template <class T>
T& World::AddComponent(GameObjectId objectId)
{
	GameObject* object = GetGameObject(objectId);
	assert(object != nullptr);

	for (std::unique_ptr<Component>& component : object->components)
	{
		if (T* existing = dynamic_cast<T*>(component.get()))
		{
			return *existing;
		}
	}

	object->components.push_back(std::make_unique<T>());
	return *dynamic_cast<T*>(object->components.back().get());
}

/// <summary>
/// 指定 GameObject に初期値付きで Component を追加し、既に同じ型があれば値を上書きする。
/// </summary>
/// <param name="objectId">Component を追加する GameObject の ID。</param>
/// <param name="componentValue">追加または上書きする Component の値。</param>
/// <returns>追加または更新した Component。</returns>
template <class T>
T& World::AddComponent(GameObjectId objectId, const T& componentValue)
{
	GameObject* object = GetGameObject(objectId);
	assert(object != nullptr);

	for (std::unique_ptr<Component>& component : object->components)
	{
		if (T* existing = dynamic_cast<T*>(component.get()))
		{
			*existing = componentValue;
			return *existing;
		}
	}

	object->components.push_back(std::make_unique<T>(componentValue));
	return *dynamic_cast<T*>(object->components.back().get());
}

/// <summary>
/// 指定 GameObject から指定型の Component を取得する。
/// </summary>
/// <param name="objectId">Component を取得する GameObject の ID。</param>
/// <returns>見つかった Component。存在しない場合は nullptr。</returns>
template <class T>
T* World::GetComponent(GameObjectId objectId)
{
	GameObject* object = GetGameObject(objectId);
	if (!object)
	{
		return nullptr;
	}

	for (std::unique_ptr<Component>& component : object->components)
	{
		if (T* typedComponent = dynamic_cast<T*>(component.get()))
		{
			return typedComponent;
		}
	}

	return nullptr;
}

/// <summary>
/// 指定 GameObject から指定型の Component を読み取り専用で取得する。
/// </summary>
/// <param name="objectId">Component を取得する GameObject の ID。</param>
/// <returns>見つかった Component。存在しない場合は nullptr。</returns>
template <class T>
const T* World::GetComponent(GameObjectId objectId) const
{
	const GameObject* object = GetGameObject(objectId);
	if (!object)
	{
		return nullptr;
	}

	for (const std::unique_ptr<Component>& component : object->components)
	{
		if (const T* typedComponent = dynamic_cast<const T*>(component.get()))
		{
			return typedComponent;
		}
	}

	return nullptr;
}

/// <summary>
/// 指定 GameObject が指定型の Component を持っているか確認する。
/// </summary>
/// <param name="objectId">確認する GameObject の ID。</param>
/// <returns>Component が存在すれば true。</returns>
template <class T>
bool World::HasComponent(GameObjectId objectId) const
{
	return GetComponent<T>(objectId) != nullptr;
}
