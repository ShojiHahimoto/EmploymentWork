#pragma once

#include "Component/TransformComponent.h"
#include "Core/GameObject.h"

enum class ParentKeepMode
{
	// 親を付け替えても localPosition / localRotation / localScale を維持する。
	// 見た目の World Transform は親の影響で変わる。
	KeepLocalTransform,

	// 親を付け替えても見た目の World Transform を維持する。
	// そのために local Transform を逆算して書き換える。
	KeepWorldTransform,
};

class TransformSystem
{
public:
	// World が持つ GameObject 群を受け取り、必要な TransformComponent を参照する。
	using TransformTable = std::vector<GameObject>;

	/// <summary>
	/// TransformComponent のローカル座標を取得する。
	/// </summary>
	/// <param name="transform">参照する TransformComponent。</param>
	/// <returns>ローカル座標。</returns>
	static const DirectX::SimpleMath::Vector3& GetLocalPosition(const TransformComponent& transform);
	/// <summary>
	/// Quaternion で保持しているローカル回転を、編集用の Euler 角度に変換して取得する。
	/// </summary>
	/// <param name="transform">参照する TransformComponent。</param>
	/// <returns>degree 単位のローカル Euler 回転。</returns>
	static DirectX::SimpleMath::Vector3 GetLocalEulerRotationDegrees(const TransformComponent& transform);
	/// <summary>
	/// TransformComponent のローカルスケールを取得する。
	/// </summary>
	/// <param name="transform">参照する TransformComponent。</param>
	/// <returns>ローカルスケール。</returns>
	static const DirectX::SimpleMath::Vector3& GetLocalScale(const TransformComponent& transform);

	/// <summary>
	/// 更新済みキャッシュから World 座標を取得する。
	/// </summary>
	/// <param name="transform">参照する TransformComponent。</param>
	/// <returns>World 座標。</returns>
	static const DirectX::SimpleMath::Vector3& GetWorldPosition(const TransformComponent& transform);
	/// <summary>
	/// 更新済みキャッシュから World 回転を取得する。
	/// </summary>
	/// <param name="transform">参照する TransformComponent。</param>
	/// <returns>World 回転の Quaternion。</returns>
	static const DirectX::SimpleMath::Quaternion& GetWorldRotation(const TransformComponent& transform);
	/// <summary>
	/// 更新済みキャッシュから World スケールを取得する。
	/// </summary>
	/// <param name="transform">参照する TransformComponent。</param>
	/// <returns>World スケール。</returns>
	static const DirectX::SimpleMath::Vector3& GetWorldScale(const TransformComponent& transform);
	/// <summary>
	/// 更新済みキャッシュから World 行列を取得する。
	/// </summary>
	/// <param name="transform">参照する TransformComponent。</param>
	/// <returns>World 行列。</returns>
	static const DirectX::SimpleMath::Matrix& GetWorldMatrix(const TransformComponent& transform);

	/// <summary>
	/// TransformComponent のローカル座標を設定し、World キャッシュ更新が必要な状態にする。
	/// </summary>
	/// <param name="transform">変更する TransformComponent。</param>
	/// <param name="position">設定するローカル座標。</param>
	static void SetLocalPosition(TransformComponent& transform, const DirectX::SimpleMath::Vector3& position);
	/// <summary>
	/// degree 単位の Euler 角を Quaternion に変換してローカル回転へ設定する。
	/// </summary>
	/// <param name="transform">変更する TransformComponent。</param>
	/// <param name="eulerDegrees">pitch(X)、yaw(Y)、roll(Z) の degree 角度。</param>
	static void SetLocalEulerRotationDegrees(TransformComponent& transform, const DirectX::SimpleMath::Vector3& eulerDegrees);
	/// <summary>
	/// Quaternion を直接ローカル回転へ設定する。
	/// </summary>
	/// <param name="transform">変更する TransformComponent。</param>
	/// <param name="rotation">設定するローカル回転 Quaternion。</param>
	static void SetLocalRotationQuaternion(TransformComponent& transform, const DirectX::SimpleMath::Quaternion& rotation);
	/// <summary>
	/// TransformComponent のローカルスケールを設定し、World キャッシュ更新が必要な状態にする。
	/// </summary>
	/// <param name="transform">変更する TransformComponent。</param>
	/// <param name="scale">設定するローカルスケール。</param>
	static void SetLocalScale(TransformComponent& transform, const DirectX::SimpleMath::Vector3& scale);

	/// <summary>
	/// 指定 Transform を別 Transform の子に設定する。
	/// </summary>
	/// <param name="transforms">親子関係を検索・更新する GameObject 配列。</param>
	/// <param name="childId">子にする GameObject の ID。</param>
	/// <param name="parentId">親にする GameObject の ID。</param>
	/// <param name="keepMode">親子付け時に World Transform を維持するかどうか。</param>
	/// <returns>親子付けに成功した場合は true。</returns>
	static bool SetParent(TransformTable& transforms, GameObjectId childId, GameObjectId parentId, ParentKeepMode keepMode);
	/// <summary>
	/// 指定 Transform の親を外す。
	/// </summary>
	/// <param name="transforms">親子関係を検索・更新する GameObject 配列。</param>
	/// <param name="childId">親を外す GameObject の ID。</param>
	/// <param name="keepMode">親を外す時に World Transform を維持するかどうか。</param>
	/// <returns>親外しに成功した場合は true。</returns>
	static bool RemoveParent(TransformTable& transforms, GameObjectId childId, ParentKeepMode keepMode);

	/// <summary>
	/// Transform 階層全体の World キャッシュを root から順に更新する。
	/// </summary>
	/// <param name="transforms">更新対象の GameObject 配列。</param>
	static void UpdateWorldTransforms(TransformTable& transforms);
	/// <summary>
	/// 親を持たない単体 Transform の World キャッシュを更新する。
	/// </summary>
	/// <param name="transform">更新する TransformComponent。</param>
	static void UpdateWorldTransform(TransformComponent& transform);

private:
	/// <summary>
	/// 指定 Transform と子孫 Transform を再帰的に dirty 状態にする。
	/// </summary>
	/// <param name="transforms">親子関係を検索する GameObject 配列。</param>
	/// <param name="objectId">dirty にする起点 GameObject の ID。</param>
	static void MarkDirtyRecursive(TransformTable& transforms, GameObjectId objectId);
	/// <summary>
	/// 親子関係変更前に、KeepWorldTransform 用の World キャッシュを最新化する。
	/// </summary>
	/// <param name="transforms">更新対象の GameObject 配列。</param>
	static void UpdateWorldTransformsBeforeHierarchyChange(TransformTable& transforms);
	/// <summary>
	/// 指定 Transform の親方向を辿り、特定 ID が祖先にいるか確認する。
	/// </summary>
	/// <param name="transforms">親子関係を検索する GameObject 配列。</param>
	/// <param name="objectId">祖先検索の起点 GameObject ID。</param>
	/// <param name="ancestorId">祖先として含まれるか確認する GameObject ID。</param>
	/// <returns>ancestorId が祖先に含まれていれば true。</returns>
	static bool HasAncestor(const TransformTable& transforms, GameObjectId objectId, GameObjectId ancestorId);
	/// <summary>
	/// 指定 GameObject から TransformComponent を検索する。
	/// </summary>
	/// <param name="transforms">検索対象の GameObject 配列。</param>
	/// <param name="objectId">検索する GameObject の ID。</param>
	/// <returns>見つかった TransformComponent。存在しない場合は nullptr。</returns>
	static TransformComponent* FindTransform(TransformTable& transforms, GameObjectId objectId);
	/// <summary>
	/// 指定 GameObject から TransformComponent を読み取り専用で検索する。
	/// </summary>
	/// <param name="transforms">検索対象の GameObject 配列。</param>
	/// <param name="objectId">検索する GameObject の ID。</param>
	/// <returns>見つかった TransformComponent。存在しない場合は nullptr。</returns>
	static const TransformComponent* FindTransform(const TransformTable& transforms, GameObjectId objectId);
	/// <summary>
	/// 親 Transform の childIds から指定子 ID を取り除く。
	/// </summary>
	/// <param name="parent">子 ID を削除する親 TransformComponent。</param>
	/// <param name="childId">削除する子 GameObject の ID。</param>
	static void RemoveChildId(TransformComponent& parent, GameObjectId childId);
	/// <summary>
	/// 親 Transform の childIds に指定子 ID を重複なしで追加する。
	/// </summary>
	/// <param name="parent">子 ID を追加する親 TransformComponent。</param>
	/// <param name="childId">追加する子 GameObject の ID。</param>
	static void AddChildId(TransformComponent& parent, GameObjectId childId);
	/// <summary>
	/// 指定 Transform と子孫 Transform の World キャッシュを再帰的に更新する。
	/// </summary>
	/// <param name="transforms">更新対象の GameObject 配列。</param>
	/// <param name="objectId">更新起点の GameObject ID。</param>
	static void UpdateWorldTransformRecursive(TransformTable& transforms, GameObjectId objectId);
	/// <summary>
	/// TransformComponent のローカル座標・回転・スケールからローカル行列を作る。
	/// </summary>
	/// <param name="transform">行列化する TransformComponent。</param>
	/// <returns>Scale、Rotation、Translation を合成したローカル行列。</returns>
	static DirectX::SimpleMath::Matrix CreateLocalMatrix(const TransformComponent& transform);
	/// <summary>
	/// World 行列を TransformComponent に保存し、World 座標・回転・スケールのキャッシュも更新する。
	/// </summary>
	/// <param name="transform">キャッシュを書き込む TransformComponent。</param>
	/// <param name="worldMatrix">保存する World 行列。</param>
	static void ApplyWorldMatrixCache(TransformComponent& transform, const DirectX::SimpleMath::Matrix& worldMatrix);
	/// <summary>
	/// World 行列を分解し、親基準へ変換済みのローカル Transform として保存する。
	/// </summary>
	/// <param name="transform">ローカル値を書き込む TransformComponent。</param>
	/// <param name="worldMatrix">分解する World 行列。</param>
	static void SetLocalFromWorldMatrix(TransformComponent& transform, const DirectX::SimpleMath::Matrix& worldMatrix);
};
