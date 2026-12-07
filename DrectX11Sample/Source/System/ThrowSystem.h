#pragma once

#include "Core/World.h"

class ThrowSystem
{
public:
	/// <summary>打撃との競合に勝った投げを予約し、接触時点の即抜け条件を記録する。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="contact">採用された投げ接触。</param>
	/// <param name="mutual">双方の投げ判定が届いた場合はtrue。</param>
	static void QueueContact(World& world, const HitCollisionResult& contact, bool mutual);
	/// <summary>掴みから成立・投げ抜け・解放までの投げ進行を更新する。</summary>
	/// <param name="world">対象の対戦World。</param>
	static void Update(World& world);
	/// <summary>決着後は成立済みの投げと投げ抜け後退だけを進める。</summary>
	/// <param name="world">対象の対戦World。</param>
	static void UpdateAfterRoundEnd(World& world);
	/// <summary>投げのフェーズと担当に合う汎用モーションIDを取得する。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="playerId">再生するプレイヤー。</param>
	/// <returns>投げに参加していなければnullptr。</returns>
	static const char* GetMotionId(const World& world, GameObjectId playerId);
	/// <summary>投げ側の解放時点で左右が入れ替わるか、移動キーと壁補正から予測する。</summary>
	/// <param name="world">成立中の投げペアを持つWorld。</param>
	/// <returns>投げ開始時と終了時の左右順が逆ならtrue。</returns>
	static bool PredictAttackerExitSwap(const World& world);

	// 投げ抜け受付中に投げ側が使う待機モーション。
	static constexpr char WaitMotion[] = "Common/ThrowWait";
	// 投げ抜け受付中に被投げ側が使う待機モーション。
	static constexpr char CaughtMotion[] = "Common/ThrownWait";
	// 投げ抜けに成功した側と、相互投げ抜けの両者が使うモーション。
	static constexpr char EscapeMotion[] = "Common/ThrowTechEscape";
	// 一方だけに投げを抜けられた投げ側が使うモーション。
	static constexpr char CounteredMotion[] = "Common/ThrowTechCountered";
};
