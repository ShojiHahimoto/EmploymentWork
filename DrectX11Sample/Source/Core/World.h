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
	// ヒットストップの残りフレーム数。
	int remainingFrames = 0;
	// 現在適用している停止の強さ。
	HitStopLevel level = HitStopLevel::None;
};

struct SpawnRequest
{
	// 生成するオブジェクトの種別。
	SpawnType type = SpawnType::DebugCube;
	// 生成時に設定する表示名。
	std::string name = "GameObject";
	// 生成時に設定する座標。
	DirectX::SimpleMath::Vector3 position = DirectX::SimpleMath::Vector3::Zero;
	// 生成時に設定する各軸の角度。単位は度。
	DirectX::SimpleMath::Vector3 rotationDegrees = DirectX::SimpleMath::Vector3::Zero;
	// キャラクターデータを参照するフォルダ。
	std::string characterFolderPath;
	// ロード済みの場合に使うキャラクターデータ。
	std::shared_ptr<const CharacterData> preparedCharacter;
};

struct DestroyRequest
{
	// 削除を予約するオブジェクトID。
	GameObjectId targetId = INVALID_GAME_OBJECT_ID;
};

struct EffectSpawnRequest
{
	// 再生するエフェクト定義の識別子。
	std::string effectDataId;
	// 発生時のワールド座標。
	DirectX::SimpleMath::Vector3 position = DirectX::SimpleMath::Vector3::Zero;
	// 左右補正に掛ける符号。右は+1、左は-1。
	float facingSign = 1.0f;
	// 追従エフェクトの対象オブジェクトID。
	GameObjectId followTargetId = INVALID_GAME_OBJECT_ID;
	// 追従型のエフェクトとして生成する場合はtrue。
	bool followTarget = false;
};

struct HitCollisionResult
{
	// 攻撃側のオブジェクトID。
	GameObjectId attackerId = INVALID_GAME_OBJECT_ID;
	// 防御側のオブジェクトID。
	GameObjectId defenderId = INVALID_GAME_OBJECT_ID;
	// 矩形の重なりから求めたエフェクトの発生座標。
	DirectX::SimpleMath::Vector3 hitPosition = DirectX::SimpleMath::Vector3::Zero;
	// 接触した技の割り当てスロット。
	std::string attackSlotId;
	// 接触した技のデータID。
	std::string attackDataId;
	// ログに使う技の表示名。
	std::string attackDisplayName;
	// ヒット時に再生する効果音の識別子。
	std::string hitSoundId;
	// ガード補正前のダメージ量。
	int damage = 10;
	// 被弾時の硬直フレーム数。
	int hitstunFrames = 30;
	// ガード時の硬直フレーム数。
	int guardstunFrames = 30;
	// 通常技・必殺技などの攻撃分類。
	AttackKind attackKind = AttackKind::Normal;
	// ガード判定で照合する攻撃属性。
	AttackHeight attackHeight = AttackHeight::High;
	// 吹き飛び・ダウンなどの反応種別。
	HitReactionType hitReactionType = HitReactionType::Normal;
	// 技を出した地上・空中の区分。
	AttackUsableState attackUsableState = AttackUsableState::Ground;
	// 接触した攻撃矩形の添字。未指定は-1。
	int hitboxIndex = -1;
	// 接触が打撃ではなく投げの場合はtrue。
	bool isThrow = false;
};

struct HitReactionRequest
{
	// 攻撃側のオブジェクトID。
	GameObjectId attackerId = INVALID_GAME_OBJECT_ID;
	// 防御側のオブジェクトID。
	GameObjectId defenderId = INVALID_GAME_OBJECT_ID;
	// 吹き飛び・ダウンなどの反応種別。
	HitReactionType hitReactionType = HitReactionType::Normal;
	// 技を出した地上・空中の区分。
	AttackUsableState attackUsableState = AttackUsableState::Ground;
	// 接触結果がガードとして確定した場合はtrue。
	bool guarded = false;
	// 硬直を適用する前に防御側が接地していた場合はtrue。
	bool defenderWasGrounded = true;
};

struct ThrowData;

enum class ThrowPhase
{
	// 処理中の投げがない。
	None,
	// 投げの接触が採用され、同フレームの投げ処理を待っている。
	Pending,
	// 両者を拘束し、被投げ側の抜け入力を受け付けている。
	TechWindow,
	// 抜け成立後、後退と抜けモーションを進めている。
	TechRecovery,
	// 投げ成立後の二体モーションを進めている。
	Executing
};

/// <summary>一組の投げを同期して進めるラウンド状態。</summary>
struct ThrowPairState
{
	// 始動側から引き継いだ成立スロットID。
	std::string slotId;
	// 成立時に選んだ投げ側モーションID。
	std::string attackerMotionId;
	// 成立時に選んだ被投げ側モーションID。
	std::string defenderMotionId;
	// 投げ側が左向きで成立し、両役の姿勢を鏡映する場合はtrue。
	bool mirrorPose = false;
	// 接触の採用から解放までの進行段階。
	ThrowPhase phase = ThrowPhase::None;
	// 採用された投げの攻撃側ID。
	GameObjectId attackerId = INVALID_GAME_OBJECT_ID;
	// 採用された投げの対象側ID。
	GameObjectId defenderId = INVALID_GAME_OBJECT_ID;
	// 受付を経由せず接触と同じフレームで抜ける場合はtrue。
	bool immediateTech = false;
	// 同時抜けとして両者に抜けた側のモーションを使う場合はtrue。
	bool mutualTech = false;
	// 現在の段階で経過したフレーム数。
	int frame = 0;
	// 受付または抜け演出に割り当てた総フレーム数。
	int duration = 0;
	// 成立演出または抜け後退を始めた時点の投げ側座標。
	DirectX::SimpleMath::Vector3 attackerStart;
	// 成立演出または抜け後退を始めた時点の被投げ側座標。
	DirectX::SimpleMath::Vector3 defenderStart;
	// 壁補正を反映した投げ側の後退先。
	DirectX::SimpleMath::Vector3 attackerEnd;
	// 壁補正を反映した被投げ側の後退先。
	DirectX::SimpleMath::Vector3 defenderEnd;
};

class World
{
public:
	static constexpr int BattlePlayerCount = 2;

	/// <summary>
	/// 既定名で GameObject を生成する。
	/// </summary>
	/// <returns>生成した GameObject の ID。</returns>
	GameObjectId CreateGameObject();
	/// <summary>
	/// 指定名を持つ GameObject を World に追加する。
	/// </summary>
	/// <param name="name">生成する GameObject の表示名。</param>
	/// <returns>生成した GameObject の ID。</returns>
	GameObjectId CreateGameObject(const std::string& name);

	/// <summary>既定名のオブジェクトを変換コンポーネント付きで生成する。</summary>
	/// <returns>生成したオブジェクトのID。</returns>
	GameObjectId CreateTransform();
	/// <summary>
	/// 指定名の GameObject を生成し、TransformComponent を追加する。
	/// </summary>
	/// <param name="name">生成する GameObject の表示名。</param>
	/// <returns>生成した GameObject の ID。</returns>
	GameObjectId CreateTransform(const std::string& name);
	/// <summary>
	/// World が保持する GameObject、生成削除リクエスト、アクティブカメラ状態を破棄する。
	/// </summary>
	void Clear();
	/// <summary>ラウンドで共有する投げ設定を登録する。</summary>
	/// <param name="data">ロード済みの共通投げ設定。</param>
	void SetCommonThrow(std::shared_ptr<const ThrowData> data);
	/// <summary>ラウンドで共有する投げ設定を取得する。</summary>
	/// <returns>投げ設定。未登録の場合はnullptr。</returns>
	const ThrowData* GetCommonThrow() const;
	// 現在進行している投げ一組の状態。
	ThrowPairState throwPair;
	// スロットIDで参照するロード済みの投げ成立データ。
	std::unordered_map<std::string, ThrowSlotData> throwSlots;

	/// <summary>World が保持している GameObject 配列を取得する。</summary>
	/// <returns>変更可能な GameObject 配列。</returns>
	std::vector<GameObject>& GetGameObjects();
	/// <summary>
	/// World が保持している GameObject 配列を読み取り専用で取得する。
	/// </summary>
	/// <returns>読み取り専用の GameObject 配列。</returns>
	const std::vector<GameObject>& GetGameObjects() const;

	/// <summary>
	/// 指定 ID の GameObject を検索する。
	/// </summary>
	/// <param name="objectId">検索する GameObject の ID。</param>
	/// <returns>見つかった GameObject。存在しない場合は nullptr。</returns>
	GameObject* GetGameObject(GameObjectId objectId);
	/// <summary>
	/// 指定 ID の GameObject を読み取り専用で検索する。
	/// </summary>
	/// <param name="objectId">検索する GameObject の ID。</param>
	/// <returns>見つかった GameObject。存在しない場合は nullptr。</returns>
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

	/// <summary>
	/// 指定 GameObject の TransformComponent を取得する。
	/// </summary>
	/// <param name="objectId">TransformComponent を取得する GameObject の ID。</param>
	/// <returns>TransformComponent。存在しない場合は nullptr。</returns>
	TransformComponent* GetTransform(GameObjectId objectId);
	/// <summary>
	/// 指定 GameObject の TransformComponent を読み取り専用で取得する。
	/// </summary>
	/// <param name="objectId">TransformComponent を取得する GameObject の ID。</param>
	/// <returns>読み取り専用の TransformComponent。存在しない場合は nullptr。</returns>
	const TransformComponent* GetTransform(GameObjectId objectId) const;

	/// <summary>
	/// 指定 GameObject を World のアクティブカメラとして登録する。
	/// </summary>
	/// <param name="cameraId">アクティブカメラにする GameObject の ID。</param>
	/// <param name="camera">登録する CameraComponent の初期値。</param>
	void SetActiveCamera(GameObjectId cameraId, const CameraComponent& camera);
	/// <summary>
	/// 現在のアクティブカメラ GameObject ID を取得する。
	/// </summary>
	/// <returns>アクティブカメラの ID。未設定の場合は INVALID_GAME_OBJECT_ID。</returns>
	GameObjectId GetActiveCameraId() const;
	/// <summary>
	/// アクティブカメラの CameraComponent を取得する。
	/// </summary>
	/// <returns>変更可能な CameraComponent。</returns>
	CameraComponent& GetActiveCamera();
	/// <summary>
	/// アクティブカメラの CameraComponent を読み取り専用で取得する。
	/// </summary>
	/// <returns>読み取り専用の CameraComponent。</returns>
	const CameraComponent& GetActiveCamera() const;
	/// <summary>
	/// World が有効なアクティブカメラを持っているか確認する。
	/// </summary>
	/// <returns>カメラ GameObject、TransformComponent、CameraComponent が揃っていれば true。</returns>
	bool HasActiveCamera() const;

	/// <summary>
	/// フレーム終端で生成する GameObject のリクエストを追加する。
	/// </summary>
	/// <param name="type">生成する GameObject の種類。</param>
	/// <param name="name">生成する GameObject の表示名。空の場合は既定名を使う。</param>
	/// <param name="position">生成時のローカル座標。</param>
	/// <param name="rotationDegrees">生成時のローカル回転角度。</param>
	/// <param name="characterFolderPath">Player 生成時に読み込む CharacterData フォルダパス。</param>
	/// <param name="preparedCharacter">ロード済みのキャラクターデータ。未指定の場合は既存の読込経路を使う。</param>
	void RequestSpawn(
		SpawnType type,
		const std::string& name,
		const DirectX::SimpleMath::Vector3& position,
		const DirectX::SimpleMath::Vector3& rotationDegrees,
		const std::string& characterFolderPath = "",
		std::shared_ptr<const CharacterData> preparedCharacter = nullptr);
	/// <summary>
	/// フレーム終端で削除する GameObject のリクエストを追加する。
	/// </summary>
	/// <param name="objectId">削除対象の GameObject ID。</param>
	void RequestDestroy(GameObjectId objectId);
	/// <summary>
	/// フレーム終端で生成するエフェクト GameObject のリクエストを追加する。
	/// </summary>
	/// <param name="effectDataId">読み込む EffectData ID。</param>
	/// <param name="position">エフェクトを発生させるワールド座標。</param>
	/// <param name="facingSign">右向きなら +1、左向きなら -1。横方向の反転に使う。</param>
	/// <param name="followTargetId">追従させる対象 GameObject ID。現段階では予約値。</param>
	/// <param name="followTarget">追従エフェクトとして扱う場合は true。</param>
	void RequestEffectSpawn(
		const std::string& effectDataId,
		const DirectX::SimpleMath::Vector3& position,
		float facingSign,
		GameObjectId followTargetId = INVALID_GAME_OBJECT_ID,
		bool followTarget = false);

	/// <summary>
	/// 蓄積されている生成リクエストを取得する。
	/// </summary>
	/// <returns>読み取り専用の生成リクエスト配列。</returns>
	const std::vector<SpawnRequest>& GetSpawnRequests() const;
	/// <summary>
	/// 蓄積されている削除リクエストを取得する。
	/// </summary>
	/// <returns>読み取り専用の削除リクエスト配列。</returns>
	const std::vector<DestroyRequest>& GetDestroyRequests() const;
	/// <summary>
	/// 蓄積されているエフェクト生成リクエストを取得する。
	/// </summary>
	/// <returns>読み取り専用のエフェクト生成リクエスト配列。</returns>
	const std::vector<EffectSpawnRequest>& GetEffectSpawnRequests() const;
	/// <summary>
	/// 生成リクエストをすべて破棄する。
	/// </summary>
	void ClearSpawnRequests();
	/// <summary>
	/// 削除リクエストをすべて破棄する。
	/// </summary>
	void ClearDestroyRequests();
	/// <summary>
	/// エフェクト生成リクエストをすべて破棄する。
	/// </summary>
	void ClearEffectSpawnRequests();

	/// <summary>
	/// HitCollisionSystem が収集した攻撃ヒット結果を追加する。
	/// </summary>
	/// <param name="result">HitResolveSystem で確定処理するヒット結果。</param>
	void AddHitCollisionResult(const HitCollisionResult& result);
	/// <summary>
	/// 蓄積されている攻撃ヒット結果を取得する。
	/// </summary>
	/// <returns>読み取り専用の攻撃ヒット結果配列。</returns>
	const std::vector<HitCollisionResult>& GetHitCollisionResults() const;
	/// <summary>
	/// 攻撃ヒット結果をすべて破棄する。
	/// </summary>
	void ClearHitCollisionResults();

	/// <summary>
	/// HitResolveSystem が確定した被弾反応リクエストを追加する。
	/// </summary>
	/// <param name="request">HitReactionSystem で処理する被弾反応リクエスト。</param>
	void AddHitReactionRequest(const HitReactionRequest& request);
	/// <summary>
	/// 蓄積されている被弾反応リクエストを取得する。
	/// </summary>
	/// <returns>読み取り専用の被弾反応リクエスト配列。</returns>
	const std::vector<HitReactionRequest>& GetHitReactionRequests() const;
	/// <summary>
	/// 被弾反応リクエストをすべて破棄する。
	/// </summary>
	void ClearHitReactionRequests();

	/// <summary>
	/// バトル用 Player の GameObject ID を指定スロットへ登録する。
	/// </summary>
	/// <param name="playerIndex">登録する Player 番号。現段階では 0 / 1 を使う。</param>
	/// <param name="objectId">登録する Player GameObject ID。</param>
	void SetBattlePlayerId(int playerIndex, GameObjectId objectId);
	/// <summary>
	/// 指定スロットのバトル用 Player GameObject ID を取得する。
	/// </summary>
	/// <param name="playerIndex">取得する Player 番号。</param>
	/// <returns>登録済み Player GameObject ID。未登録の場合は INVALID_GAME_OBJECT_ID。</returns>
	GameObjectId GetBattlePlayerId(int playerIndex) const;
	/// <summary>
	/// 指定 Player の相手側 Player GameObject ID を取得する。
	/// </summary>
	/// <param name="objectId">自分側の Player GameObject ID。</param>
	/// <returns>相手側 Player GameObject ID。見つからない場合は INVALID_GAME_OBJECT_ID。</returns>
	GameObjectId GetOpponentBattlePlayerId(GameObjectId objectId) const;

	/// <summary>
	/// BattleScene の勝敗結果を World に記録する。
	/// </summary>
	/// <param name="result">確定した勝敗結果。</param>
	void SetBattleResult(BattleResult result);
	/// <summary>
	/// 現在記録されている BattleScene の勝敗結果を取得する。
	/// </summary>
	/// <returns>勝敗結果。未決着の場合は BattleResult::None。</returns>
	BattleResult GetBattleResult() const;
	/// <summary>
	/// BattleScene の勝敗結果が確定しているか確認する。
	/// </summary>
	/// <returns>勝敗結果が None 以外なら true。</returns>
	bool HasBattleResult() const;
	/// <summary>
	/// BattleScene の勝敗結果を未決着状態へ戻す。
	/// </summary>
	void ClearBattleResult();

	/// <summary>
	/// ヒット/ガード/相打ち確定後、対戦オブジェクトを止めるヒットストップを予約する。
	/// </summary>
	/// <param name="level">今回発生させるヒットストップの段階。</param>
	/// <param name="frames">停止させるフレーム数。</param>
	void RequestHitStop(HitStopLevel level, int frames);
	/// <summary>
	/// 現在発生中のヒットストップを 1 フレーム進める。
	/// </summary>
	void AdvanceHitStopFrame();
	/// <summary>
	/// 対戦オブジェクトを止めるヒットストップ中か確認する。
	/// </summary>
	/// <returns>残りヒットストップフレームがあれば true。</returns>
	bool IsHitStopActive() const;
	/// <summary>
	/// 現在のヒットストップ状態を取得する。
	/// </summary>
	/// <returns>ヒットストップの残りフレーム数と段階。</returns>
	const HitStopState& GetHitStopState() const;
	/// <summary>
	/// Scene 終了やリセット時にヒットストップ状態を破棄する。
	/// </summary>
	void ClearHitStop();

	/// <summary>
	/// 指定 GameObject とその子孫を、リクエストを介さず即時削除する。
	/// </summary>
	/// <param name="objectId">削除対象の GameObject ID。</param>
	void DestroyGameObjectImmediate(GameObjectId objectId);

private:
	// ラウンド内で両プレイヤーが参照する共通投げ設定。
	std::shared_ptr<const ThrowData> commonThrow;
	// このWorldが所有するオブジェクトと、そのコンポーネント。
	std::vector<GameObject> gameObjects;
	// 生成システムが次回の処理で取り出すオブジェクト生成要求。
	std::vector<SpawnRequest> spawnRequests;
	// 削除システムが次回の処理で取り出すオブジェクト削除要求。
	std::vector<DestroyRequest> destroyRequests;
	// エフェクトオブジェクトの生成要求。
	std::vector<EffectSpawnRequest> effectSpawnRequests;
	// 同じフレームの接触判定が収集した、解決待ちの結果。
	std::vector<HitCollisionResult> hitCollisionResults;
	// 接触解決から被弾反応システムへ渡す、移動と状態変更の要求。
	std::vector<HitReactionRequest> hitReactionRequests;
	// 対戦枠順のプレイヤーID。空き枠は無効ID。
	std::array<GameObjectId, BattlePlayerCount> battlePlayerIds = { INVALID_GAME_OBJECT_ID, INVALID_GAME_OBJECT_ID };
	// 現在の対戦結果。決着前はNone。
	BattleResult battleResult = BattleResult::None;
	// 対戦全体に適用しているヒットストップの状態。
	HitStopState hitStopState;
	// 次に生成するオブジェクトへ割り当てるID。
	GameObjectId nextObjectId = 1;

	// 描画とカメラ更新に使うカメラのID。未登録は無効ID。
	GameObjectId activeCameraId = INVALID_GAME_OBJECT_ID;

	/// <summary>
	/// 指定 GameObject と子孫の ID を、削除対象リストへ再帰的に追加する。
	/// </summary>
	/// <param name="objectId">起点となる GameObject の ID。</param>
	/// <param name="destroyIds">削除対象 ID を蓄積する配列。</param>
	void CollectDestroyIdsRecursive(GameObjectId objectId, std::vector<GameObjectId>& destroyIds) const;
	/// <summary>
	/// 指定 ID が ID 配列に含まれているか確認する。
	/// </summary>
	/// <param name="objectIds">検索対象の ID 配列。</param>
	/// <param name="objectId">含まれているか確認する ID。</param>
	/// <returns>配列に ID が含まれていれば true。</returns>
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

	// 同じ型が登録済みなら、その個体を再利用する。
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

	// 同じ型があれば値だけ更新し、未登録の場合だけ新しい個体を追加する。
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
