#include "System/ThrowSystem.h"

#include "Component/StateComponent.h"
#include "Component/HitBoxComponent.h"
#include "Component/VelocityComponent.h"
#include "Component/InputHistoryComponent.h"
#include "Component/CommandBufferComponent.h"
#include "Data/ThrowData.h"
#include "Data/MotionData.h"
#include "System/MovementSystem.h"
#include "System/HitResolveSystem.h"
#include "System/StateUpdateSystem.h"
#include "System/MotionSystem.h"
#include "System/EmbedResolveSystem.h"
#include "System/TransformSystem.h"

#include <algorithm>
#include <cmath>

using DirectX::SimpleMath::Vector3;

namespace
{
	constexpr float TechTargetGap = 12.0f;
	constexpr int DefaultTechFrames = 14;

	/// <summary>通常行動を中断し、投げ専用の状態とフレームへ切り替える。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="id">変更するプレイヤー。</param>
	/// <param name="action">切り替え先。</param>
	void SetAction(World& world, GameObjectId id, PlayerActionState action)
	{
		if (auto* state = world.GetComponent<StateComponent>(id))
		{
			if (state->currentActionState == PlayerActionState::ThrowLocked
				&& action != PlayerActionState::ThrowLocked && state->isGrounded)
			{
				// 地上で拘束が終わったら原点Yを0に戻す。
				if (auto* transform = world.GetTransform(id))
				{
					auto position = TransformSystem::GetLocalPosition(*transform);
					position.y = 0.0f;
					TransformSystem::SetLocalPosition(*transform, position);
				}
			}

			state->currentActionState = action;
			state->actionFrame = 0;
			state->actionDurationFrames = 0;
			state->hitstunRequested = false;
		}
		if (auto* velocity = world.GetComponent<VelocityComponent>(id))
		{
			MovementSystem::SetVelocity(*velocity, Vector3::Zero);
		}
		if (auto* hitBox = world.GetComponent<HitBoxComponent>(id))
		{
			hitBox->currentAttack = {};
		}
		if (auto* commands = world.GetComponent<CommandBufferComponent>(id))
		{
			commands->commands = {};
		}
	}

	/// <summary>掴まれた側に今フレームの投げ入力があるかを確認する。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="id">投げられたプレイヤー。</param>
	/// <returns>専用入力が今フレーム押された場合はtrue。</returns>
	bool HasTechInput(const World& world, GameObjectId id)
	{
		const auto* history = world.GetComponent<InputHistoryComponent>(id);
		return history && history->storedFrameCount > 0 && history->latestFrameIndex >= 0
			&& history->frames[history->latestFrameIndex].throwButton.trigger;
	}

	/// <summary>指定方向に、押し合い判定の端が壁に触れるまでの移動余地を求める。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="id">プレイヤー。</param>
	/// <param name="x">現在の基準座標。</param>
	/// <param name="sign">移動方向。右が正。</param>
	/// <returns>壁を越えずに移動できる距離。</returns>
	float AvailableSpace(const World& world, GameObjectId id, float x, float sign)
	{
		const auto* hitBox = world.GetComponent<HitBoxComponent>(id);
		const auto* state = world.GetComponent<StateComponent>(id);
		if (hitBox && state && hitBox->pushBox.enabled)
		{
			const float facing = state->facingDirection == FacingDirection::Right ? 1.0f : -1.0f;
			x += hitBox->pushBox.offset.x * facing + hitBox->pushBox.size.x * 0.5f * sign;
		}

		const float wall = sign < 0.0f ? EmbedResolveSystem::StageMinX : EmbedResolveSystem::StageMaxX;
		return std::max(0.0f, (wall - x) * sign);
	}

	/// <summary>通常の投げ接触時に、被投げ側だけを掴み位置へ寄せる。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="attackerX">掴んだ側の基準座標。</param>
	/// <param name="defender">位置を補正する被投げ側のTransform。</param>
	void MoveDefenderIntoGrab(World& world, float attackerX, TransformComponent& defender)
	{
		auto position = TransformSystem::GetLocalPosition(defender);
		const float offset = attackerX - position.x;
		const float distance = std::abs(offset) - ThrowData::GrabGap;
		if (distance <= 0.0f)
		{
			return;
		}

		const float sign = offset > 0.0f ? 1.0f : -1.0f;
		const float space = AvailableSpace(world, world.throwPair.defenderId, position.x, sign);
		position.x += std::min(distance, space) * sign;
		TransformSystem::SetLocalPosition(defender, position);
	}

	/// <summary>両者を解放し、この投げを終了する。</summary>
	/// <param name="world">対象の対戦World。</param>
	void ReleasePair(World& world)
	{
		auto& pair = world.throwPair;
		for (const auto id : {pair.attackerId, pair.defenderId})
		{
			const auto* state = world.GetComponent<StateComponent>(id);
			if (state && state->currentActionState == PlayerActionState::ThrowLocked)
			{
				SetAction(world, id, state->isGrounded ? PlayerActionState::Idle : PlayerActionState::Fall);
			}
		}

		pair = {};
	}

	/// <summary>成立モーションの指定フレームで相手のHPを減らす。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="data">投げの共通設定。</param>
	/// <param name="damageFrame">両役の長さに収めたダメージ発生フレーム。</param>
	void ApplyThrowDamage(World& world, const ThrowData& data, int damageFrame)
	{
		const auto& pair = world.throwPair;
		if (pair.phase != ThrowPhase::Executing || pair.frame != damageFrame)
		{
			return;
		}

		HitResolveSystem::ApplyDamage(world, pair.defenderId, data.damage);
	}

	/// <summary>投げの移動が終わった側を拘束から解放する。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="id">解放する選手。</param>
	/// <param name="defender">被投げ側の場合はtrue。</param>
	/// <param name="swapped">掴み時から両者の左右が入れ替わった場合はtrue。</param>
	void ReleaseThrowRole(World& world, GameObjectId id, bool defender, bool swapped)
	{
		auto* state = world.GetComponent<StateComponent>(id);
		auto* transform = world.GetTransform(id);
		if (swapped)
		{
			// ダウンを評価する前に、向きと描画回転を同時に切り替える。
			const bool left = state->facingDirection == FacingDirection::Right;
			state->facingDirection = left ? FacingDirection::Left : FacingDirection::Right;
			TransformSystem::SetLocalEulerRotationDegrees(*transform, Vector3(0.0f, left ? 90.0f : -90.0f, 0.0f));
		}

		// 投げ側は成立モーションの縦移動を終え、開始時の地上基準へ戻る。
		if (!defender)
		{
			auto position = TransformSystem::GetLocalPosition(*transform);
			position.y = world.throwPair.attackerStart.y;
			TransformSystem::SetLocalPosition(*transform, position);
			state->isGrounded = true;
			if (auto* velocity = world.GetComponent<VelocityComponent>(id))
			{
				velocity->velocity.y = 0.0f;
			}

			SetAction(world, id, PlayerActionState::Idle);
			return;
		}

		// 被投げ側は終了位置の接地に応じてダウンか空中のけぞりへ進む。
		if (TransformSystem::GetLocalPosition(*transform).y <= 0.0f)
		{
			state->isGrounded = true;
		}

		const bool grounded = state->isGrounded;
		SetAction(world, id, grounded ? PlayerActionState::Down : PlayerActionState::AirHitstun);
		if (grounded)
		{
			state->downMotionType = DownMotionType::ThrowLanding;
			state->actionDurationFrames = StateUpdateSystem::GetDownFrames(DownMotionType::ThrowLanding);
		}
	}

	/// <summary>移動キーと壁際の補正から指定フレームの投げ位置を求める。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="frame">評価する投げフレーム。</param>
	/// <param name="positions">現在位置を受け取り、移動後の位置を返す。</param>
	/// <param name="locked">このフレームに移動を適用する役。</param>
	/// <param name="release">このフレームに解放する役。</param>
	void CalculateThrowPositions(const World& world, int frame, Vector3 (&positions)[2],
		bool (&locked)[2], bool (&release)[2])
	{
		auto& pair = world.throwPair;
		const GameObjectId ids[] = {pair.attackerId, pair.defenderId};
		const Vector3 origins[] = {pair.attackerStart, pair.defenderStart};
		const std::string* motions[] = {&pair.attackerMotionId, &pair.defenderMotionId};
		const auto& slot = world.throwSlots.at(pair.slotId);
		float minShift[2]{};
		float maxShift[2]{};

		for (int role = 0; role < 2; ++role)
		{
			auto* state = world.GetComponent<StateComponent>(ids[role]);
			if (state->currentActionState != PlayerActionState::ThrowLocked)
			{
				continue;
			}

			const auto* motion = MotionDataManager::GetMotionData(*motions[role]);
			if (frame >= motion->totalFrames)
			{
				release[role] = true;
				continue;
			}

			locked[role] = true;
			Vector3 offset = Vector3::Zero;
			// 役ごとの実移動キーを共通フレームで読む。
			const auto& keys = role == 0 ? slot.attackerMovement : slot.defenderMovement;
			const auto movement = MovementSystem::SampleAttackMovementOffset(keys, frame);
			offset = Vector3(movement.x, movement.y, 0.0f);
			if (state->facingDirection == FacingDirection::Left)
			{
				offset.x = -offset.x;
			}

			// 拘束開始位置に今の移動キーを足す。
			const float x = positions[role].x;
			positions[role] = origins[role] + offset;
			// 各役が壁を越えない補正範囲を求める。
			minShift[role] = x - AvailableSpace(world, ids[role], x, -1.0f) - positions[role].x;
			maxShift[role] = x + AvailableSpace(world, ids[role], x, 1.0f) - positions[role].x;
		}

		// 両者に共通する壁補正の範囲を求める。
		const float sharedMin = std::max(minShift[0], minShift[1]);
		const float sharedMax = std::min(maxShift[0], maxShift[1]);
		const bool shared = locked[0] && locked[1] && sharedMin <= sharedMax;
		for (int role = 0; role < 2; ++role)
		{
			if (!locked[role])
			{
				continue;
			}

			positions[role].x += shared ? std::clamp(0.0f, sharedMin, sharedMax)
				: std::clamp(0.0f, minShift[role], maxShift[role]);
		}
	}

	/// <summary>成立モーションを共通フレームで進め、各役の終端で拘束を解除する。</summary>
	/// <param name="world">対象の対戦World。</param>
	void ApplyThrowFrame(World& world)
	{
		auto& pair = world.throwPair;
		const GameObjectId ids[] = {pair.attackerId, pair.defenderId};
		const auto& slot = world.throwSlots.at(pair.slotId);
		const std::string* motions[] = {&pair.attackerMotionId, &pair.defenderMotionId};
		Vector3 positions[] = {TransformSystem::GetLocalPosition(*world.GetTransform(ids[0])),
			TransformSystem::GetLocalPosition(*world.GetTransform(ids[1]))};
		bool locked[2]{};
		bool release[2]{};
		CalculateThrowPositions(world, pair.frame, positions, locked, release);

		// 拘束中の役だけに計算結果を反映する。
		for (int role = 0; role < 2; ++role)
		{
			if (locked[role])
			{
				TransformSystem::SetLocalPosition(*world.GetTransform(ids[role]), positions[role]);
			}
		}

		// 壁補正後の左右順を掴み時と比べ、終了した役だけを解放する。
		if (release[0] || release[1])
		{
			const float startGap = pair.defenderStart.x - pair.attackerStart.x;
			const float gap = TransformSystem::GetLocalPosition(*world.GetTransform(ids[1])).x
				- TransformSystem::GetLocalPosition(*world.GetTransform(ids[0])).x;
			const bool swapped = startGap * gap < 0.0f;
			for (int role = 0; role < 2; ++role)
			{
				if (release[role])
				{
					ReleaseThrowRole(world, ids[role], role == 1, swapped);
				}
			}
		}

		// 両役が拘束されているフレームだけダメージを適用する。
		if (locked[0] && locked[1])
		{
			const auto* data = world.GetCommonThrow();
			if (data)
			{
				const int lastFrame = std::min(MotionDataManager::GetMotionData(*motions[0])->totalFrames,
					MotionDataManager::GetMotionData(*motions[1])->totalFrames) - 1;
				const int damageFrame = slot.damageFrame < 0 ? lastFrame : std::min(slot.damageFrame, lastFrame);
				ApplyThrowDamage(world, *data, damageFrame);
			}
		}

		if (!locked[0] && !locked[1])
		{
			pair = {};
		}
	}

	/// <summary>両役の保存済みモーションを使い、成立演出の0フレーム目を反映する。</summary>
	/// <param name="world">対象の対戦World。</param>
	void BeginThrow(World& world)
	{
		auto& pair = world.throwPair;
		// 受付が終わった時点で、選んだ枠の成立モーションへ切り替える。
		pair.attackerMotionId = BuildThrowMotionId(pair.slotId, false);
		pair.defenderMotionId = BuildThrowMotionId(pair.slotId, true);
		if (!world.throwSlots.contains(pair.slotId) || !MotionDataManager::GetMotionData(pair.attackerMotionId)
			|| !MotionDataManager::GetMotionData(pair.defenderMotionId))
		{
			ReleasePair(world);
			return;
		}

		pair.phase = ThrowPhase::Executing;
		pair.frame = 0;
		pair.attackerStart = TransformSystem::GetLocalPosition(*world.GetTransform(pair.attackerId));
		pair.defenderStart = TransformSystem::GetLocalPosition(*world.GetTransform(pair.defenderId));
		ApplyThrowFrame(world);
	}

	/// <summary>投げ抜け成立時の処理。抜けモーションの再生時間と、壁を考慮した後退先を決める。</summary>
	/// <param name="world">対象の対戦World。</param>
	/// <param name="attacker">投げ側の現在位置。</param>
	/// <param name="defender">被投げ側の現在位置。</param>
	void BeginTech(World& world, const Vector3& attacker, const Vector3& defender)
	{
		auto& pair = world.throwPair;
		pair.phase = ThrowPhase::TechRecovery;
		pair.frame = 0;
		pair.duration = 1;
		for (const auto id : {pair.attackerId, pair.defenderId})
		{
			const auto* motion = MotionDataManager::GetMotionData(ThrowSystem::GetMotionId(world, id));
			pair.duration = std::max(pair.duration, motion ? motion->totalFrames : DefaultTechFrames);
			SetAction(world, id, PlayerActionState::ThrowLocked);
		}

		const auto* attackerState = world.GetComponent<StateComponent>(pair.attackerId);
		const float sign = attacker.x == defender.x
			? (attackerState->facingDirection == FacingDirection::Right ? 1.0f : -1.0f)
			: (attacker.x < defender.x ? 1.0f : -1.0f);
		const float attackerSpace = AvailableSpace(world, pair.attackerId, attacker.x, -sign);
		const float defenderSpace = AvailableSpace(world, pair.defenderId, defender.x, sign);
		const float needed = std::min(std::max(0.0f, TechTargetGap - std::abs(defender.x - attacker.x)),
			attackerSpace + defenderSpace);
		const float attackerDistance = std::clamp(needed * 0.5f,
			std::max(0.0f, needed - defenderSpace), std::min(needed, attackerSpace));

		pair.attackerStart = attacker;
		pair.defenderStart = defender;
		pair.attackerEnd = attacker - Vector3(attackerDistance * sign, 0, 0);
		pair.defenderEnd = defender + Vector3((needed - attackerDistance) * sign, 0, 0);
	}
}

/// <summary>打撃との競合に勝った投げを予約し、接触時点の即抜け条件を記録する。</summary>
/// <param name="world">対象の対戦World。</param>
/// <param name="contact">採用された投げ接触。</param>
/// <param name="mutual">双方の投げ判定が届いた場合はtrue。</param>
void ThrowSystem::QueueContact(World& world, const HitCollisionResult& contact, bool mutual)
{
	auto& pair = world.throwPair;
	const auto* data = world.GetCommonThrow();
	const auto* defender = world.GetComponent<StateComponent>(contact.defenderId);
	const auto* attacker = world.GetComponent<StateComponent>(contact.attackerId);
	if (pair.phase != ThrowPhase::None || !data || !defender || !attacker
		|| !world.throwSlots.contains(attacker->throwSlotId))
	{
		return;
	}

	pair.phase = ThrowPhase::Pending;
	// 掴みから成立まで、二体を同じ基準で鏡映する。
	pair.mirrorPose = attacker->facingDirection == FacingDirection::Left;
	pair.attackerId = contact.attackerId;
	pair.slotId = attacker->throwSlotId;
	pair.defenderId = contact.defenderId;
	const bool defenderCanTechImmediately = defender->currentActionState == PlayerActionState::ThrowStartup
		&& defender->actionFrame < GetAttackActiveEndFrameExclusive(data->frame);
	const bool simultaneousInput = defenderCanTechImmediately && attacker
		&& attacker->actionFrame == defender->actionFrame;
	pair.mutualTech = mutual || simultaneousInput;
	pair.immediateTech = mutual || defenderCanTechImmediately;
	pair.duration = data->throwTechFrames;
}

/// <summary>投げ抜け受付と後退を、両者に共通のフレームで進める。</summary>
/// <param name="world">対象の対戦World。</param>
void ThrowSystem::Update(World& world)
{
	//投げ状態を取得
	auto& pair = world.throwPair;
	if (pair.phase == ThrowPhase::None)
	{
		return;
	}

	//コンポーネント取得
	auto* attacker = world.GetTransform(pair.attackerId);
	auto* defender = world.GetTransform(pair.defenderId);
	const auto* attackerState = world.GetComponent<StateComponent>(pair.attackerId);
	const auto* defenderState = world.GetComponent<StateComponent>(pair.defenderId);
	if (!attacker || !defender || !attackerState || !defenderState)
	{
		ReleasePair(world);
		return;
	}

	if (pair.phase == ThrowPhase::Executing)
	{
		++pair.frame;
		ApplyThrowFrame(world);
		return;
	}

	const auto attackerPosition = TransformSystem::GetLocalPosition(*attacker);
	const auto defenderPosition = TransformSystem::GetLocalPosition(*defender);

	//投げが発生した場合処理する
	if (pair.phase == ThrowPhase::Pending)
	{
		//両者が同フレームで投げ入力をしていた場合そのまま投げ抜けに進む
		if (pair.immediateTech)
		{
			BeginTech(world, attackerPosition, defenderPosition);
		}
		else
		{
			//投げの進行度合いを投げ抜け受け付け中にする
			pair.phase = ThrowPhase::TechWindow;
			//掴まれた側の座標を補正する
			MoveDefenderIntoGrab(world, attackerPosition.x, *defender);
			//投げを行うために、両者の状態を書き換える
			SetAction(world, pair.attackerId, PlayerActionState::ThrowLocked);
			SetAction(world, pair.defenderId, PlayerActionState::ThrowLocked);
			if (pair.duration == 0)
			{
				BeginThrow(world);
			}
		}
		return;
	}

	//投げ抜け受付中
	if (pair.phase == ThrowPhase::TechWindow)
	{
		//投げ入力があったら投げ抜けに進む
		if (HasTechInput(world, pair.defenderId))
		{
			BeginTech(world, attackerPosition, defenderPosition);
		}
		//猶予フレームが終わったら投げに進む
		else if (++pair.frame >= pair.duration)
		{
			BeginThrow(world);
		}
		return;
	}

	++pair.frame;
	const float t = std::min(1.0f, static_cast<float>(pair.frame) / std::max(1, pair.duration - 1));
	const float remaining = 1.0f - t;
	const float eased = 1.0f - remaining * remaining;
	TransformSystem::SetLocalPosition(*attacker, Vector3::Lerp(pair.attackerStart, pair.attackerEnd, eased));
	TransformSystem::SetLocalPosition(*defender, Vector3::Lerp(pair.defenderStart, pair.defenderEnd, eased));
	if (pair.frame >= pair.duration)
	{
		ReleasePair(world);
	}
}

/// <summary>決着後は成立済みの投げと投げ抜け後退だけを進める。</summary>
/// <param name="world">対象の対戦World。</param>
void ThrowSystem::UpdateAfterRoundEnd(World& world)
{
	const auto phase = world.throwPair.phase;
	if (phase == ThrowPhase::Pending || phase == ThrowPhase::TechWindow)
	{
		ReleasePair(world);
		return;
	}

	Update(world);
}

/// <summary>投げ側の解放時点で左右が入れ替わるか、移動キーと壁補正から予測する。</summary>
/// <param name="world">成立中の投げペアを持つWorld。</param>
/// <returns>投げ開始時と終了時の左右順が逆ならtrue。</returns>
bool ThrowSystem::PredictAttackerExitSwap(const World& world)
{
	const auto& pair = world.throwPair;
	const auto* motion = MotionDataManager::GetMotionData(pair.attackerMotionId);
	const auto* attacker = world.GetTransform(pair.attackerId);
	const auto* defender = world.GetTransform(pair.defenderId);
	if (!motion || !attacker || !defender)
	{
		return false;
	}

	// 現在位置より先の移動だけを計算する。投げモーション（もしくは投げられモーション）が終わっている場合は現在位置に残す。
	Vector3 positions[] = {TransformSystem::GetLocalPosition(*attacker), TransformSystem::GetLocalPosition(*defender)};
	for (int frame = pair.frame + 1; frame <= motion->totalFrames; ++frame)
	{
		bool locked[2]{};
		bool release[2]{};
		CalculateThrowPositions(world, frame, positions, locked, release);
	}

	const float startGap = pair.defenderStart.x - pair.attackerStart.x;
	return startGap * (positions[1].x - positions[0].x) < 0.0f;
}

/// <summary>投げのフェーズと担当に合う汎用モーションIDを取得する。</summary>
/// <param name="world">対象の対戦World。</param>
/// <param name="playerId">再生するプレイヤー。</param>
/// <returns>投げに参加していなければnullptr。</returns>
const char* ThrowSystem::GetMotionId(const World& world, GameObjectId playerId)
{
	const auto& pair = world.throwPair;
	const bool attacker = playerId == pair.attackerId;
	if (!attacker && playerId != pair.defenderId)
	{
		return nullptr;
	}

	if (pair.phase == ThrowPhase::TechWindow)
	{
		return attacker ? WaitMotion : CaughtMotion;
	}
	if (pair.phase == ThrowPhase::Executing)
	{
		return attacker ? pair.attackerMotionId.c_str() : pair.defenderMotionId.c_str();
	}
	if (pair.phase == ThrowPhase::TechRecovery)
	{
		return attacker && !pair.mutualTech ? CounteredMotion : EscapeMotion;
	}

	return nullptr;
}
