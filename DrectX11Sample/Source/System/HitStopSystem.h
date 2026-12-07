#pragma once

#include "Core/World.h"

struct HitCollisionResult;

struct HitStopFrameSettings
{
	// ガード成立時の停止フレーム数。
	int guardFrames = 3;
	// 通常技がヒットしたときの停止フレーム数。
	int normalAttackFrames = 6;
	// 必殺技がヒットしたときの停止フレーム数。
	int specialAttackFrames = 9;
	// 相打ち時の停止フレーム数。
	int clashFrames = 11;
};

class HitStopSystem
{
public:
	/// <summary>対戦のヒットストップを1フレーム進める。</summary>
	/// <param name="world">ヒットストップ状態を保持するWorld。</param>
	static void Update(World& world);

	/// <summary>確定した接触結果に応じてヒットストップを要求する。</summary>
	/// <param name="world">ヒットストップの要求先。</param>
	/// <param name="result">攻撃種別を含む接触結果。</param>
	/// <param name="guarded">ガードとして解決された場合はtrue。</param>
	/// <param name="mutualHit">同一フレームで相打ちになった場合はtrue。</param>
	static void RequestFromResolvedHit(
		World& world,
		const HitCollisionResult& result,
		bool guarded,
		bool mutualHit);

	/// <summary>指定段階の停止フレーム数を取得する。</summary>
	/// <param name="level">取得対象のヒットストップ段階。</param>
	/// <returns>停止フレーム数。停止なしの場合は0。</returns>
	static int GetHitStopFrames(HitStopLevel level);

	/// <summary>ヒットストップの共通設定を取得する。</summary>
	/// <returns>ガード・通常技・必殺技・相打ちごとの停止フレーム設定。</returns>
	static const HitStopFrameSettings& GetFrameSettings();

private:
	/// <summary>接触の解決結果に対応するヒットストップ段階を判定する。</summary>
	/// <param name="result">攻撃種別を含む接触結果。</param>
	/// <param name="guarded">ガード成立ならtrue。</param>
	/// <param name="mutualHit">相打ち成立ならtrue。</param>
	/// <returns>適用するヒットストップ段階。</returns>
	static HitStopLevel DecideHitStopLevel(const HitCollisionResult& result, bool guarded, bool mutualHit);
};
