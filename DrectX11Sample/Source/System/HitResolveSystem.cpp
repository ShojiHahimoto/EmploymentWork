#include "System/HitResolveSystem.h"

#include "Component/HealthComponent.h"
#include "Component/HitBoxComponent.h"
#include "Component/InputHistoryComponent.h"
#include "Component/StateComponent.h"
#include "Core/GameObject.h"
#include "Core/Debugger.h"
#include "System/HitStopSystem.h"
#include "Manager/SoundManager.h"
#include "Core/World.h"
#include "System/ThrowSystem.h"
#include <algorithm>

#include <vector>

namespace
{
	constexpr int GuardDamageDivisor = 10;
	constexpr const char* HitSparkEffectDataId = "HitSpark";
	constexpr const char* GuardSparkEffectDataId = "GuardSpark";

	/// <summary>
	/// AttackData に SE 指定がない場合に使う既定ヒット SE を取得する。
	/// </summary>
	/// <param name="attackKind">通常攻撃か必殺技か。</param>
	/// <returns>SoundManager に登録する音源 ID。</returns>
	const char* GetDefaultHitSoundId(AttackKind attackKind)
	{
		return attackKind == AttackKind::Special ? SoundIds::HitHard : SoundIds::HitNormal;
	}

	/// <summary>
	/// ログ表示用に GameObject 名を取得する。
	/// </summary>
	/// <param name="world">検索対象の World。</param>
	/// <param name="objectId">名前を取得する GameObject ID。</param>
	/// <returns>GameObject 名。存在しない場合は Unknown。</returns>
	const char* GetObjectNameOrUnknown(const World& world, GameObjectId objectId)
	{
		const GameObject* object = world.GetGameObject(objectId);
		if (!object)
		{
			return "Unknown";
		}

		return object->name.c_str();
	}

	/// <summary>
	/// ガード硬直以外の状態で、後ろ入力による通常ガードを受け付けてよいか確認する。
	/// </summary>
	/// <param name="actionState">防御側の現在 ActionState。</param>
	/// <returns>Idle / Crouch / 歩き / 将来用ガード姿勢なら true。</returns>
	bool CanGuardByActionState(PlayerActionState actionState)
	{
		return actionState == PlayerActionState::Idle
			|| actionState == PlayerActionState::Crouch
			|| actionState == PlayerActionState::StandGuard
			|| actionState == PlayerActionState::CrouchGuard
			|| actionState == PlayerActionState::FrontWalk
			|| actionState == PlayerActionState::BackWalk;
	}

	/// <summary>
	/// 現在の向きに対して、テンキー方向から立ち/しゃがみガード種別を取得する。
	/// </summary>
	/// <param name="facingDirection">防御側の現在向き。</param>
	/// <param name="direction">InputHistoryFrame に保存されたテンキー方向。</param>
	/// <returns>ガード入力があれば GuardType。なければ None。</returns>
	GuardType GetGuardTypeFromDirection(FacingDirection facingDirection, int direction)
	{
		if (facingDirection == FacingDirection::Right)
		{
			if (direction == 4)
			{
				return GuardType::Stand;
			}
			if (direction == 1)
			{
				return GuardType::Crouch;
			}
			return GuardType::None;
		}

		if (direction == 6)
		{
			return GuardType::Stand;
		}
		if (direction == 3)
		{
			return GuardType::Crouch;
		}

		return GuardType::None;
	}

	/// <summary>
	/// 攻撃属性とガード姿勢の組み合わせから、ガード可能か判定する。
	/// </summary>
	/// <param name="attackHeight">攻撃側の上段/中段/下段属性。</param>
	/// <param name="guardType">防御側の立ち/しゃがみガード種別。</param>
	/// <returns>組み合わせ上ガード可能なら true。</returns>
	bool CanGuardAttackHeight(AttackHeight attackHeight, GuardType guardType)
	{
		if (guardType == GuardType::None)
		{
			return false;
		}

		switch (attackHeight)
		{
		case AttackHeight::Mid:
			return guardType == GuardType::Stand;
		case AttackHeight::Low:
			return guardType == GuardType::Crouch;
		case AttackHeight::High:
		default:
			return true;
		}
	}

	/// <summary>
	/// InputHistoryComponent から最新フレームの入力履歴を取得する。
	/// </summary>
	/// <param name="inputHistory">検索対象の InputHistoryComponent。</param>
	/// <returns>最新入力履歴。存在しない場合は nullptr。</returns>
	const InputHistoryFrame* GetLatestInputHistoryFrame(const InputHistoryComponent* inputHistory)
	{
		if (!inputHistory
			|| inputHistory->latestFrameIndex < 0
			|| inputHistory->storedFrameCount <= 0)
		{
			return nullptr;
		}

		return &inputHistory->frames[inputHistory->latestFrameIndex];
	}

	/// <summary>
	/// 今回の攻撃接触をどのガード種別として解決できるか確認する。
	/// </summary>
	/// <param name="world">防御側 Component を取得する World。</param>
	/// <param name="result">HitCollisionSystem が収集した攻撃接触結果。</param>
	/// <returns>ガード成立時の GuardType。不成立なら None。</returns>
	GuardType ResolveGuardType(World& world, const HitCollisionResult& result)
	{
		const StateComponent* state = world.GetComponent<StateComponent>(result.defenderId);
		if (!state)
		{
			return GuardType::None;
		}

		// ガード硬直中は後ろ入力の有無に関係なく連続ガードとして扱う。
		if (state->currentActionState == PlayerActionState::StandGuardstun)
		{
			return CanGuardAttackHeight(result.attackHeight, GuardType::Stand)
				? GuardType::Stand
				: GuardType::None;
		}
		if (state->currentActionState == PlayerActionState::CrouchGuardstun)
		{
			return CanGuardAttackHeight(result.attackHeight, GuardType::Crouch)
				? GuardType::Crouch
				: GuardType::None;
		}

		if (!state->isGrounded || !CanGuardByActionState(state->currentActionState))
		{
			return GuardType::None;
		}

		const InputHistoryComponent* inputHistory = world.GetComponent<InputHistoryComponent>(result.defenderId);
		const InputHistoryFrame* inputFrame = GetLatestInputHistoryFrame(inputHistory);
		if (!inputFrame)
		{
			return GuardType::None;
		}

		const GuardType guardType = GetGuardTypeFromDirection(state->facingDirection, inputFrame->direction);
		return CanGuardAttackHeight(result.attackHeight, guardType) ? guardType : GuardType::None;
	}

	/// <summary>
	/// ガード時の削りダメージを計算する。
	/// </summary>
	/// <param name="damage">本来の攻撃ダメージ。</param>
	/// <returns>本来ダメージの 1/10。0 以下の攻撃なら 0。</returns>
	int CalculateGuardDamage(int damage)
	{
		if (damage <= 0)
		{
			return 0;
		}

		return damage / GuardDamageDivisor;
	}

	/// <summary>
	/// 相打ちを判定する。同一フレーム内に相手側からの攻撃結果があるか確認する。
	/// </summary>
	/// <param name="results">HitCollisionSystem が収集した同一フレームのヒット結果一覧。</param>
	/// <param name="target">相打ち判定したいヒット結果。</param>
	/// <returns>target と逆向きのヒット結果があれば true。</returns>
	bool HasMutualHitResult(
		const std::vector<HitCollisionResult>& results,
		const HitCollisionResult& target)
	{
		for (const HitCollisionResult& result : results)
		{
			if (!result.isThrow && result.attackerId == target.defenderId
				&& result.defenderId == target.attackerId)
			{
				return true;
			}
		}

		return false;
	}

	/// <summary>
	/// 攻撃側の向きから、エフェクトの横反転に使う符号を取得する。
	/// </summary>
	/// <param name="world">攻撃側 StateComponent を取得する World。</param>
	/// <param name="attackerId">攻撃側 GameObject ID。</param>
	/// <returns>右向きなら +1、左向きなら -1。</returns>
	float GetEffectFacingSign(const World& world, GameObjectId attackerId)
	{
		const StateComponent* state = world.GetComponent<StateComponent>(attackerId);
		if (!state)
		{
			return 1.0f;
		}

		return state->facingDirection == FacingDirection::Right ? 1.0f : -1.0f;
	}
}

void HitResolveSystem::UpdateCombos(World& world, bool endCombos)
{
	for (int side = 0; side < World::BattlePlayerCount; ++side)
	{
		// 既に終了した表示だけ残り時間を進める。
		const auto id = world.GetBattlePlayerId(side);
		auto* health = world.GetComponent<HealthComponent>(id);
		const auto* state = world.GetComponent<StateComponent>(id);
		if (!health || !state)
		{
			continue;
		}

		if (health->comboHits < 2 && health->comboDisplayFrames > 0)
		{
			--health->comboDisplayFrames;
		}

		// 硬直が解けたフレームから、新しい打撃は別のコンボに数える。
		const auto action = state->currentActionState;
		if (endCombos || (action != PlayerActionState::Hitstun && action != PlayerActionState::AirHitstun))
		{
			health->comboHits = 0;
		}
	}
}

void HitResolveSystem::Update(World& world)
{
	// 同一フレームの打撃と投げをまとめて参照できるよう、接触結果を取得する。
	const std::vector<HitCollisionResult> results = world.GetHitCollisionResults();
	if (results.empty())
	{
		world.ClearHitCollisionResults();
		return;
	}

	// 硬直で攻撃情報が解除される前に、成立した打撃をまとめて接触済みにする。
	for (const HitCollisionResult& result : results)
	{
		if (!result.isThrow)
		{
			MarkAttackAsHit(world, result.attackerId);
		}
	}

	for (const HitCollisionResult& result : results)
	{
		if (result.isThrow)
		{
			continue;
		}

		// 打撃のガード、相打ち、ダメージを判定し、硬直を適用する前の接地状態を控える。
		const GuardType guardType = ResolveGuardType(world, result);
		const bool guarded = guardType != GuardType::None;
		const bool mutualHit = !guarded && HasMutualHitResult(results, result);
		const int resolvedDamage = guarded ? CalculateGuardDamage(result.damage) : result.damage;
		const StateComponent* defenderState = world.GetComponent<StateComponent>(result.defenderId);
		const bool defenderWasGrounded = defenderState ? defenderState->isGrounded : true;

		DebugLog(
			guarded ? "[Guard] " : "[Hit] ",
			GetObjectNameOrUnknown(world, result.attackerId),
			" -> ",
			GetObjectNameOrUnknown(world, result.defenderId),
			" slot=",
			result.attackSlotId,
			" attack=",
			result.attackDisplayName.empty() ? result.attackDataId : result.attackDisplayName,
			" damage=",
			resolvedDamage,
			guarded ? " guardstunFrames=" : " hitstunFrames=",
			guarded ? result.guardstunFrames : result.hitstunFrames,
			" hitbox=",
			result.hitboxIndex);

		// ガード判定に応じたダメージと演出を反映し、防御側を対応する硬直へ移す。
		ApplyDamage(world, result.defenderId, resolvedDamage);
		HitStopSystem::RequestFromResolvedHit(world, result, guarded, mutualHit);
		world.RequestEffectSpawn(
			guarded ? GuardSparkEffectDataId : HitSparkEffectDataId,
			result.hitPosition,
			GetEffectFacingSign(world, result.attackerId));
		if (guarded)
		{
			ApplyGuardstun(world, result.defenderId, result.guardstunFrames, guardType);
		}
		else
		{
			SoundManager::GetInstance().PlaySE(
				result.hitSoundId.empty() ? GetDefaultHitSoundId(result.attackKind) : result.hitSoundId);
			// 被弾状態を書き換える前に打撃を数え、2ヒット目から表示を差し替える。
			if (auto* health = world.GetComponent<HealthComponent>(result.defenderId))
			{
				++health->comboHits;
				if (health->comboHits >= 2)
				{
					constexpr int holdFrames = 30;
					health->displayComboHits = health->comboHits;
					health->comboDisplayFrames = holdFrames + ComboFadeFrames;
				}
			}
			ApplyHitstun(world, result.defenderId, result.hitstunFrames);
		}

		// 移動や吹き飛びは、被弾前の接地状態を添えて後続システムへ渡す。
		QueueHitReaction(world, result, guarded, defenderWasGrounded);
	}

	// 同じ二人の間で打撃と投げが重なったら打撃を優先する。
	for (const auto& candidate : results)
	{
		if (!candidate.isThrow)
		{
			continue;
		}

		const auto samePair = [&candidate](const HitCollisionResult& other)
		{
			return (other.attackerId == candidate.attackerId && other.defenderId == candidate.defenderId)
				|| (other.attackerId == candidate.defenderId && other.defenderId == candidate.attackerId);
		};
		const bool strikeWins = std::any_of(results.begin(), results.end(), [&samePair](const auto& other)
		{
			return !other.isThrow && samePair(other);
		});
		if (strikeWins)
		{
			continue;
		}

		// 逆方向にも投げが成立したかを調べ、最初の有効候補を投げシステムへ渡す。
		const bool mutual = std::any_of(results.begin(), results.end(), [&candidate](const auto& other)
		{
			return other.isThrow && other.attackerId == candidate.defenderId && other.defenderId == candidate.attackerId;
		});
		ThrowSystem::QueueContact(world, candidate, mutual);
		break;
	}

	world.ClearHitCollisionResults();
}

void HitResolveSystem::MarkAttackAsHit(World& world, GameObjectId attackerId)
{
	HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(attackerId);
	if (!hitBox)
	{
		return;
	}

	hitBox->currentAttack.hasHit = true;
}

void HitResolveSystem::ApplyDamage(World& world, GameObjectId defenderId, int damage)
{
	// 決着後はHPとダメージの蓄積を維持する。
	if (world.HasBattleResult())
	{
		return;
	}

	HealthComponent* health = world.GetComponent<HealthComponent>(defenderId);
	if (!health)
	{
		return;
	}

	// 前の硬直が解けていたら、今回の減算前のHPから新しい蓄積を始める。
	if (!ShouldHoldDamage(world, defenderId))
	{
		health->damageGroupStartHp = health->currentHp;
	}

	// 削りが0のガードでは蓄積の基準だけ更新し、HPは維持する。
	if (damage <= 0)
	{
		return;
	}

	// 実HPは0を下限とし、この時点の残量をログに出す。
	health->currentHp -= damage;
	if (health->currentHp < 0)
	{
		health->currentHp = 0;
	}

	DebugLog(
		"[Health] ",
		GetObjectNameOrUnknown(world, defenderId),
		" HP=",
		health->currentHp,
		"/",
		health->maxHp);
}

bool HitResolveSystem::ShouldHoldDamage(const World& world, GameObjectId playerId)
{
	const auto* state = world.GetComponent<StateComponent>(playerId);
	if (!state)
	{
		return false;
	}

	// 硬直・ダウンでは被弾前のゲージを残し、投げ拘束では成立中の被投げ側だけ残す。
	const auto& pair = world.throwPair;
	switch (state->currentActionState)
	{
	case PlayerActionState::ThrowLocked:
		return pair.phase == ThrowPhase::Executing && pair.defenderId == playerId;
	case PlayerActionState::Hitstun:
	case PlayerActionState::StandGuardstun:
	case PlayerActionState::CrouchGuardstun:
	case PlayerActionState::AirHitstun:
	case PlayerActionState::Down:
		return true;
	default:
		return false;
	}
}

void HitResolveSystem::RestoreTrainingHealth(World& world)
{
	// 被弾中の表示を保持する枠を除き、現在HPを最大値へ戻す。
	for (int side = 0; side < World::BattlePlayerCount; ++side)
	{
		const auto id = world.GetBattlePlayerId(side);
		auto* health = world.GetComponent<HealthComponent>(id);
		if (health && !ShouldHoldDamage(world, id))
		{
			health->currentHp = health->maxHp;
			health->damageGroupStartHp = health->currentHp;
		}
	}
}

void HitResolveSystem::ApplyHitstun(World& world, GameObjectId defenderId, int hitstunFrames)
{
	// 接地中の縦追従を解除し、被弾硬直のフレーム管理を初期化する。
	StateComponent* state = world.GetComponent<StateComponent>(defenderId);
	if (state)
	{
		if (state->isGrounded)
		{
			state->cameraYFollowMode = CameraYFollowMode::None;
		}

		state->currentActionState = PlayerActionState::Hitstun;
		state->actionFrame = 0;
		++state->hitstunRevision;
		state->hitstunDurationFrames = hitstunFrames;
		state->hitstunRequested = false;
	}

	// 防御側が実行中だった攻撃を解除する。
	HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(defenderId);
	if (hitBox)
	{
		hitBox->currentAttack.slotId.clear();
		hitBox->currentAttack.hasHit = false;
	}
}

void HitResolveSystem::ApplyGuardstun(
	World& world,
	GameObjectId defenderId,
	int guardstunFrames,
	GuardType guardType)
{
	// 成立した立ち・しゃがみガードに対応する硬直を先頭から開始する。
	StateComponent* state = world.GetComponent<StateComponent>(defenderId);
	if (state)
	{
		state->cameraYFollowMode = CameraYFollowMode::None;
		state->currentActionState = guardType == GuardType::Crouch
			? PlayerActionState::CrouchGuardstun
			: PlayerActionState::StandGuardstun;
		state->actionFrame = 0;
		state->guardstunDurationFrames = guardstunFrames;
		state->hitstunRequested = false;
	}

	// ガード硬直に持ち越さないよう、実行中の攻撃を解除する。
	HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(defenderId);
	if (hitBox)
	{
		hitBox->currentAttack.slotId.clear();
		hitBox->currentAttack.hasHit = false;
	}
}

void HitResolveSystem::QueueHitReaction(
	World& world,
	const HitCollisionResult& result,
	bool guarded,
	bool defenderWasGrounded)
{
	// ガード時は通常反応を指定し、移動処理で参照する被弾前の条件を保存する。
	HitReactionRequest request;
	request.attackerId = result.attackerId;
	request.defenderId = result.defenderId;
	request.hitReactionType = guarded ? HitReactionType::Normal : result.hitReactionType;
	request.attackUsableState = result.attackUsableState;
	request.guarded = guarded;
	request.defenderWasGrounded = defenderWasGrounded;
	world.AddHitReactionRequest(request);
}
