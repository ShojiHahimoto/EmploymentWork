#pragma once

class World;

class SpawnDestroySystem
{
public:
	/// <summary>ワールドに保留された削除と生成の要求を処理する。</summary>
	/// <param name="world">オブジェクトと各要求キューを所有するWorld。</param>
	static void Update(World& world);

private:
	/// <summary>
	/// World に蓄積された SpawnRequest を処理し、種類ごとの初期 Component を持つ GameObject を生成する。
	/// </summary>
	/// <param name="world">生成リクエストと GameObject を保持する World。</param>
	static void ApplySpawnRequests(World& world);
	/// <summary>
	/// World に蓄積された EffectSpawnRequest を処理し、EffectComponent を持つ GameObject を生成する。
	/// </summary>
	/// <param name="world">エフェクト生成リクエストと GameObject を保持する World。</param>
	static void ApplyEffectSpawnRequests(World& world);
	/// <summary>
	/// World に蓄積された DestroyRequest を処理し、対象 GameObject を削除する。
	/// </summary>
	/// <param name="world">削除リクエストと GameObject を保持する World。</param>
	static void ApplyDestroyRequests(World& world);
};
