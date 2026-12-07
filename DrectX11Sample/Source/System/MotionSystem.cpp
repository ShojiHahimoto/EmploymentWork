#include "System/MotionSystem.h"

#include "Component/CharacterAttackDataComponent.h"
#include "Data/KeyframeSearch.h"
#include "Data/MotionSkeletonDefinition.h"
#include "Component/HitBoxComponent.h"
#include "Component/ModelComponent.h"
#include "Component/MotionPlayerComponent.h"
#include "Component/StateComponent.h"
#include "Data/MotionData.h"
#include "Core/World.h"
#include "Data/ThrowData.h"
#include "System/ThrowSystem.h"

#include <DirectXMath.h>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace
{
	constexpr const char* CommonIdleMotionDataId = "Common/Idle";
	constexpr const char* CommonDownMotionDataId = "Common/Down";
	constexpr const char* CommonAirToDownMotionDataId = "Common/AirToDown";
	constexpr bool EnableMotionTransitionBlend = true;
	constexpr int DefaultCommonBlendFrames = 3;
	constexpr int NoMotionBlendFrames = 0;


	/// <summary>成立した投げの共通姿勢に拘束されているか調べる。</summary>
	/// <param name="world">投げペアを保持するWorld。</param>
	/// <param name="id">対象プレイヤー。</param>
	/// <param name="state">現在の行動。</param>
	/// <returns>成立投げの拘束中ならtrue。</returns>
	bool UsesThrowPose(const World& world, GameObjectId id, const StateComponent& state)
	{
		const auto& pair = world.throwPair;
		return pair.phase == ThrowPhase::Executing && state.currentActionState == PlayerActionState::ThrowLocked
			&& (pair.attackerId == id || pair.defenderId == id);
	}

	/// <summary>通常の向き、または二体投げの開始方向から鏡映の有無を決める。</summary>
	/// <param name="world">投げペアを保持するWorld。</param>
	/// <param name="id">対象プレイヤー。</param>
	/// <param name="state">現在の行動と向き。</param>
	/// <returns>表示姿勢を鏡映する場合はtrue。</returns>
	bool ShouldMirrorPose(const World& world, GameObjectId id, const StateComponent& state)
	{
		const auto& pair = world.throwPair;
		const bool caught = pair.phase == ThrowPhase::TechWindow
			&& state.currentActionState == PlayerActionState::ThrowLocked
			&& (pair.attackerId == id || pair.defenderId == id);
		return caught || UsesThrowPose(world, id, state) ? pair.mirrorPose
			: state.facingDirection == FacingDirection::Left;
	}


	/// <summary>
	/// 遷移先 ActionState がモーションブレンド対象か確認する。
	/// </summary>
	/// <param name="nextActionState">遷移後の PlayerActionState。</param>
	/// <returns>ブレンド対象なら true。</returns>
	bool ShouldBlendIntoActionState(PlayerActionState nextActionState)
	{
		switch (nextActionState)
		{
		case PlayerActionState::Idle:
		case PlayerActionState::Crouch:
		case PlayerActionState::StandGuard:
		case PlayerActionState::CrouchGuard:
		case PlayerActionState::FrontWalk:
		case PlayerActionState::BackWalk:
		case PlayerActionState::VerticalJumpStartup:
		case PlayerActionState::FrontJumpStartup:
		case PlayerActionState::BackJumpStartup:
		case PlayerActionState::VerticalJump:
		case PlayerActionState::FrontJump:
		case PlayerActionState::BackJump:
		case PlayerActionState::Fall:
		case PlayerActionState::GroundAttack:
		case PlayerActionState::ThrowStartup:
		case PlayerActionState::AirAttack:
		case PlayerActionState::LandingRecovery:
		case PlayerActionState::Hitstun:
		case PlayerActionState::StandGuardstun:
		case PlayerActionState::CrouchGuardstun:
		case PlayerActionState::AirHitstun:
		case PlayerActionState::Down:
		case PlayerActionState::WakeUp:
			return true;
		default:
			return true;
		}
	}

}

/// <summary>モデル付き GameObject の姿勢 Component を初期化し、毎フレーム描画用スキニング行列へ更新する。</summary>
/// <param name="world">ModelComponent と SkeletonPoseComponent を検索する World。
/// 対象World。</param>
/// <param name="syncState">対戦状態に再生対象を同期する場合true。タイトルの演出再生ではfalse。
/// 対戦状態から再生対象を同期する場合true。</param>
/// <param name="presentationAttack">状態同期をしない演出の攻撃データ。待機中はnullptr。
/// 演出再生中の攻撃データ。通常再生はnullptr。</param>
/// <remarks>姿勢と再生時計を更新する。タイトル用の演出では状態同期を無効にできる。</remarks>
void MotionSystem::Update(World& world, bool syncState, const AttackData* presentationAttack)
{
	UpdatePose(world, syncState, presentationAttack, false, false);
}

/// <summary>対戦プレイヤーの姿勢から床へ接触する高さを計算する。</summary>
/// <param name="world">対戦World。</param>
/// <param name="predict">trueなら再生状態を変更せず、接触判定前の床位置を測る。</param>
/// <param name="syncState">対戦ステートとモーションを同期する場合はtrue。</param>
void MotionSystem::EvaluateBattleFloor(World& world, bool predict, bool syncState)
{
	UpdatePose(world, syncState, nullptr, true, predict);
}

/// <summary>モーション姿勢を評価し、必要に応じて床接触の高さを測る。</summary>
/// <param name="world">対象World。</param>
/// <param name="syncState">対戦ステートに再生を同期する場合はtrue。</param>
/// <param name="presentationAttack">演出用の攻撃データ。対戦ではnullptr。</param>
/// <param name="measureFloor">対戦プレイヤーの床接触を測る場合はtrue。</param>
/// <param name="predict">評価を一時コピー上で行う場合はtrue。</param>
void MotionSystem::UpdatePose(World& world, bool syncState, const AttackData* presentationAttack,
	bool measureFloor, bool predict)
{
	for (GameObject& object : world.GetGameObjects())
	{
		const ModelComponent* modelComponent = world.GetComponent<ModelComponent>(object.id);
		SkeletonPoseComponent* pose = world.GetComponent<SkeletonPoseComponent>(object.id);
		if (!modelComponent || !pose)
		{
			continue;
		}

		// 再生を進めず床との接触を調べる場合は、対戦プレイヤーだけを処理する。
		auto* state = world.GetComponent<StateComponent>(object.id);
		if (predict && (!state || object.tag != GameObjectTag::Player))
		{
			continue;
		}

		const ModelResource* model = ModelResourceManager::GetModel(modelComponent->resourceKey);
		if (!model)
		{
			continue;
		}

		SkeletonPoseComponent scratchPose;
		MotionPlayerComponent scratchPlayer;
		MotionPlayerComponent* motionPlayer = world.GetComponent<MotionPlayerComponent>(object.id);
		if (predict)
		{
			// 元の再生フレームを変えずに床との接触を調べるため、姿勢と再生状態をコピーする。
			scratchPose = *pose;
			pose = &scratchPose;
			if (motionPlayer)
			{
				scratchPlayer = *motionPlayer;
				motionPlayer = &scratchPlayer;
			}
		}

		// 初回とモデル変更時に骨格を初期化する。
		if (!pose->initialized || pose->sourceModelKey != modelComponent->resourceKey)
		{
			MotionPose::InitializeSkeletonPose(*pose, *model, modelComponent->resourceKey);
			pose->poseMirrored = false;
			pose->poseWasThrow = false;
			pose->poseWasThrowAttacker = false;
		}

		const bool battlePlayer = state && object.tag == GameObjectTag::Player;
		const bool throwing = battlePlayer && UsesThrowPose(world, object.id, *state);
		const bool mirror = battlePlayer && ShouldMirrorPose(world, object.id, *state);
		const bool throwLanding = battlePlayer && state->currentActionState == PlayerActionState::Down
			&& state->downMotionType == DownMotionType::ThrowLanding;
		const auto* transform = world.GetTransform(object.id);

		// 行動に再生データとフレームを合わせる。
		if (motionPlayer && syncState)
		{
			const bool enteringThrow = throwing && !pose->poseWasThrow;
			const bool enteringGrab = !throwing && world.throwPair.phase == ThrowPhase::TechWindow
				&& state && state->currentActionState == PlayerActionState::ThrowLocked
				&& motionPlayer->boundActionState != PlayerActionState::ThrowLocked;
			SyncMotionPlayerFromState(world, object.id, *motionPlayer, *pose);
			if (!throwing && pose->poseWasThrowAttacker)
			{
				// 投げ側の拘束解除では、確定済みの向きで次の姿勢を直接適用する。
				motionPlayer->blending = false;
				motionPlayer->blendFrame = 0;
				motionPlayer->blendDurationFrames = 0;
				motionPlayer->blendFromBonePoses.clear();
				motionPlayer->blendFromRootOffset = Vector3::Zero;
			}
			else if (!throwLanding && (enteringGrab || throwing != pose->poseWasThrow))
			{
				const bool mirrorChanged = mirror != pose->poseMirrored;
				if (EnableMotionTransitionBlend && (enteringThrow || mirrorChanged))
				{
					// 成立時は両役で同時にブレンドし、鏡映が変わる場合だけ元姿勢を変換する。
					if (mirrorChanged)
					{
						SkeletonPose blendStart;
						MotionPose::MirrorPose(*pose, blendStart, *model);
						motionPlayer->blendFromBonePoses = std::move(blendStart.bonePoses);
					}
					else
					{
						motionPlayer->blendFromBonePoses = pose->bonePoses;
					}
					motionPlayer->blendFromRootOffset = Vector3::Zero;
					motionPlayer->blendDurationFrames = DefaultCommonBlendFrames;
					motionPlayer->blendFrame = 0;
					motionPlayer->blending = true;
				}
			}
		}

		// 実行中の打撃データをスロットから取得する。
		const HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(object.id);
		const CharacterAssignedAttackData* assignedAttack = nullptr;
		if (state && hitBox && (state->currentActionState == PlayerActionState::GroundAttack
			|| state->currentActionState == PlayerActionState::AirAttack))
		{
			assignedAttack = FindAssignedAttack(world.GetComponent<CharacterAttackDataComponent>(object.id),
				hitBox->currentAttack.slotId);
		}

		const AttackData* activeAttack = syncState
			? (assignedAttack ? &assignedAttack->attack : nullptr) : presentationAttack;

		// 投げは地上、打撃は技データの基準姿勢を使う。
		std::optional<AttackUsableState> actionBase;
		if (syncState && state && (state->currentActionState == PlayerActionState::ThrowStartup
			|| (state->currentActionState == PlayerActionState::ThrowLocked && world.throwPair.phase == ThrowPhase::Executing)))
		{
			actionBase = AttackUsableState::Ground;
		}
		else if (activeAttack)
		{
			actionBase = activeAttack->usableState;
		}

		// 再生中のモーションを姿勢に反映する。
		const bool swapThrowExit = syncState && throwing && world.throwPair.attackerId == object.id
			&& ThrowSystem::PredictAttackerExitSwap(world);
		const bool applied = motionPlayer && ApplyMotionPlayer(*pose, *motionPlayer, *model, actionBase,
			swapThrowExit, mirror);
		if (applied && syncState && state && state->currentActionState == PlayerActionState::ThrowLocked
			&& world.throwPair.phase == ThrowPhase::Executing)
		{
			// 成立した投げはZだけを描画位置に加える。
			const auto* motion = MotionDataManager::GetMotionData(motionPlayer->motionDataId);
			const float depth = motion ? SampleThrowDepth(*motion, world.throwPair.frame, motion->totalFrames) : 0.0f;
			motionPlayer->visualRootOffset = Vector3(0.0f, 0.0f, depth);
		}

#if defined(_DEBUG)
		// 再生姿勢がなければデバッグ姿勢を使う。
		if (!applied && pose->enableDebugPose)
		{
			ApplyDebugPose(*pose, *model);
		}
#endif

		// 確定した骨の姿勢をスキン行列に変換する。
		if (mirror)
		{
			// 表示用の行列だけを鏡映し、次回のブレンド元は書き換えない。
			SkeletonPose displayed;
			MotionPose::MirrorPose(*pose, displayed, *model);
			MotionPose::UpdateSkinningMatrices(displayed, *model);
			pose->boneModelMatrices.swap(displayed.boneModelMatrices);
			pose->skinningMatrices.swap(displayed.skinningMatrices);
		}
		else
		{
			MotionPose::UpdateSkinningMatrices(*pose, *model);
		}
		pose->poseMirrored = mirror;
		pose->poseWasThrow = throwing;
		pose->poseWasThrowAttacker = throwing && world.throwPair.attackerId == object.id;
		if (measureFloor && state && object.tag == GameObjectTag::Player)
		{
			if (transform)
			{
				// 原点を基準に姿勢の最低Yを測る。
				const Matrix modelTransform = Matrix::CreateScale(transform->localScale)
					* Matrix::CreateFromQuaternion(transform->localRotation);
				state->poseFloorOffsetY = model->GetLowestPointY(modelTransform, &pose->skinningMatrices)
					+ (motionPlayer ? motionPlayer->visualRootOffset.y : 0.0f);
			}
		}
	}
}


/// <summary>
/// 現在の PlayerActionState と実行中攻撃スロットから MotionPlayerComponent の再生対象を更新する。
/// </summary>
/// <param name="world">State / HitBox / CharacterAttackData を取得する World。</param>
/// <param name="objectId">同期対象の GameObject ID。</param>
/// <param name="player">更新する MotionPlayerComponent。</param>
void MotionSystem::SyncMotionPlayerFromState(
	World& world,
	GameObjectId objectId,
	MotionPlayerComponent& player,
	const SkeletonPoseComponent& currentPose)
{
	const StateComponent* state = world.GetComponent<StateComponent>(objectId);
	const HitBoxComponent* hitBox = world.GetComponent<HitBoxComponent>(objectId);
	const CharacterAttackDataComponent* attackData = world.GetComponent<CharacterAttackDataComponent>(objectId);
	if (!state)
	{
		return;
	}

	// 打撃以外は行動に対応するモーションを選ぶ。
	if (!IsAttackActionState(state->currentActionState))
	{
		const auto* throwData = world.GetCommonThrow();
		const char* commonMotionDataId = GetCommonMotionDataId(*state);
		if (state->currentActionState == PlayerActionState::ThrowStartup && throwData)
		{
			commonMotionDataId = throwData->motionDataId.c_str();
		}
		else if (state->currentActionState == PlayerActionState::ThrowLocked)
		{
			const char* id = ThrowSystem::GetMotionId(world, objectId);
			commonMotionDataId = id && MotionDataManager::GetMotionData(id) ? id : CommonIdleMotionDataId;
		}
		if (!commonMotionDataId || commonMotionDataId[0] == '\0')
		{
			if (player.stateDriven)
			{
				player.motionDataId.clear();
				player.currentFrame = 0;
				player.playing = false;
				player.blending = false;
				player.blendFrame = 0;
				player.blendDurationFrames = 0;
				player.blendFromBonePoses.clear();
				player.blendFromRootOffset = Vector3::Zero;
				player.boundActionState = state->currentActionState;
				player.boundAttackSlotId.clear();
			}
			return;
		}

		const bool restarted = !player.stateDriven
			|| player.motionDataId != commonMotionDataId
			|| player.boundActionState != state->currentActionState;
		if (restarted)
		{
			StartMotionBlend(player, currentPose, player.boundActionState, state->currentActionState);
		}

		player.stateDriven = true;
		player.motionDataId = commonMotionDataId;
		if (player.boundActionState == PlayerActionState::ThrowLocked
			|| state->currentActionState == PlayerActionState::ThrowLocked)
		{
			player.holdFinalFrame = state->currentActionState == PlayerActionState::ThrowLocked;
		}
		player.boundActionState = state->currentActionState;
		player.boundAttackSlotId.clear();
		player.looping = player.forceIdleLoop && state->currentActionState == PlayerActionState::Idle;
		if (restarted)
		{
			player.playing = true;
		}
		if (state->currentActionState == PlayerActionState::ThrowLocked && world.throwPair.phase == ThrowPhase::Executing)
		{
			// 投げの両役を共通フレームに合わせる。
			player.currentFrame = world.throwPair.frame;
			player.playing = false;
			return;
		}

		if (state->currentActionState == PlayerActionState::Down && state->downMotionType == DownMotionType::ThrowLanding)
		{
			const auto* motion = MotionDataManager::GetMotionData(commonMotionDataId);
			// 投げからのダウンは最終姿勢で止める。
			player.currentFrame = motion ? std::max(0, motion->totalFrames - 1) : 0;
			player.blending = false;
			player.playing = false;
			return;
		}

		player.currentFrame = state->currentActionState == PlayerActionState::ThrowStartup
			? state->actionFrame : (restarted ? 0 : std::max(0, player.currentFrame));
		return;
	}

	// 技スロットがなければ状態連動の再生を解除する。
	if (!hitBox || !attackData || hitBox->currentAttack.slotId.empty())
	{
		if (player.stateDriven)
		{
			player.motionDataId.clear();
			player.currentFrame = 0;
			player.playing = false;
			player.blending = false;
			player.blendFrame = 0;
			player.blendDurationFrames = 0;
			player.blendFromBonePoses.clear();
			player.blendFromRootOffset = Vector3::Zero;
			player.boundActionState = state->currentActionState;
			player.boundAttackSlotId.clear();
		}
		return;
	}

	const CharacterAssignedAttackData* assignedAttack = FindAssignedAttack(attackData, hitBox->currentAttack.slotId);
	// 技にモーションがなければ再生を止める。
	if (!assignedAttack || assignedAttack->attack.motionDataId.empty())
	{
		if (player.stateDriven)
		{
			player.motionDataId.clear();
			player.currentFrame = 0;
			player.playing = false;
			player.blending = false;
			player.blendFrame = 0;
			player.blendDurationFrames = 0;
			player.blendFromBonePoses.clear();
			player.blendFromRootOffset = Vector3::Zero;
			player.boundActionState = state->currentActionState;
			player.boundAttackSlotId = hitBox->currentAttack.slotId;
		}
		return;
	}

	const bool restarted = !player.stateDriven
		|| player.motionDataId != assignedAttack->attack.motionDataId
		|| player.boundActionState != state->currentActionState
		|| player.boundAttackSlotId != hitBox->currentAttack.slotId
		|| state->actionFrame == 0;
	if (restarted)
	{
		StartMotionBlend(player, currentPose, player.boundActionState, state->currentActionState);
	}

	player.stateDriven = true;
	player.motionDataId = assignedAttack->attack.motionDataId;
	player.boundActionState = state->currentActionState;
	player.boundAttackSlotId = hitBox->currentAttack.slotId;
	player.looping = false;
	if (restarted)
	{
		player.playing = true;
	}
	if (restarted)
	{
		player.currentFrame = 0;
	}
	else if (player.playing)
	{
		// 打撃の再生位置を技の進行フレームに合わせる。
		player.currentFrame = std::max(0, state->actionFrame);
	}
}

/// <summary>
/// CharacterAttackDataComponent から指定 slotId の技データを探す。
/// </summary>
/// <param name="attackData">検索対象の CharacterAttackDataComponent。</param>
/// <param name="attackSlotId">検索する攻撃スロット ID。</param>
/// <returns>見つかった割り当て技。存在しない場合は nullptr。</returns>
const CharacterAssignedAttackData* MotionSystem::FindAssignedAttack(
	const CharacterAttackDataComponent* attackData,
	const std::string& attackSlotId)
{
	if (!attackData || attackSlotId.empty())
	{
		return nullptr;
	}

	for (const CharacterAssignedAttackData& assignedAttack : attackData->attacks)
	{
		if (assignedAttack.slotId == attackSlotId)
		{
			return &assignedAttack;
		}
	}

	return nullptr;
}

/// <summary>
/// PlayerActionState に対応する汎用 MotionData ID を取得する。
/// </summary>
/// <param name="state">確認する PlayerActionState と補助状態。</param>
/// <returns>Common Motion の ID。未対応の場合は空文字。</returns>
const char* MotionSystem::GetCommonMotionDataId(const StateComponent& state)
{
	switch (state.currentActionState)
	{
	case PlayerActionState::Idle:
		return CommonIdleMotionDataId;
	case PlayerActionState::Crouch:
		return "Common/Crouch";
	case PlayerActionState::StandGuard:
	case PlayerActionState::StandGuardstun:
		return "Common/Guard";
	case PlayerActionState::CrouchGuard:
	case PlayerActionState::CrouchGuardstun:
		return "Common/CrouchGuard";
	case PlayerActionState::FrontWalk:
		return "Common/WalkForward";
	case PlayerActionState::BackWalk:
		return "Common/WalkBack";
	case PlayerActionState::VerticalJumpStartup:
	case PlayerActionState::FrontJumpStartup:
	case PlayerActionState::BackJumpStartup:
		return "Common/JumpStart";
	case PlayerActionState::VerticalJump:
	case PlayerActionState::FrontJump:
	case PlayerActionState::BackJump:
	case PlayerActionState::Fall:
		return "Common/JumpLoop";
	case PlayerActionState::AirHitstun:
		return "Common/AirHitstun";

	case PlayerActionState::LandingRecovery:
		return CommonIdleMotionDataId;
	case PlayerActionState::Hitstun:
		return "Common/Hitstun";
	case PlayerActionState::Down:
		return state.downMotionType == DownMotionType::AirToDown || state.downMotionType == DownMotionType::ThrowLanding
			? CommonAirToDownMotionDataId
			: CommonDownMotionDataId;
	case PlayerActionState::WakeUp:
		return "Common/Wakeup";
	case PlayerActionState::GroundAttack:
	case PlayerActionState::AirAttack:
	default:
		return "";
	}
}

/// <summary>
/// モーション遷移時のブレンドフレーム数を取得する。全体設定が無効なら即時に切り替える。
/// </summary>
/// <param name="previousActionState">遷移前の PlayerActionState。</param>
/// <param name="nextActionState">遷移後の PlayerActionState。</param>
/// <returns>ブレンドするフレーム数。0 の場合は即時切り替え。</returns>
int MotionSystem::GetMotionBlendFrames(PlayerActionState previousActionState, PlayerActionState nextActionState)
{
	if (!EnableMotionTransitionBlend || previousActionState == nextActionState)
	{
		return NoMotionBlendFrames;
	}

	return ShouldBlendIntoActionState(nextActionState) ? DefaultCommonBlendFrames : NoMotionBlendFrames;
}

/// <summary>
/// モーション切り替え直前に表示されていた姿勢を保存し、必要ならブレンドを開始する。
/// </summary>
/// <param name="player">ブレンド情報を書き込む MotionPlayerComponent。</param>
/// <param name="currentPose">遷移直前に SkeletonPoseComponent が保持していた表示中姿勢。</param>
/// <param name="previousActionState">遷移前の PlayerActionState。</param>
/// <param name="nextActionState">遷移後の PlayerActionState。</param>
void MotionSystem::StartMotionBlend(
	MotionPlayerComponent& player,
	const SkeletonPoseComponent& currentPose,
	PlayerActionState previousActionState,
	PlayerActionState nextActionState)
{
	const int blendFrames = player.stateDriven
		? GetMotionBlendFrames(previousActionState, nextActionState)
		: NoMotionBlendFrames;

	if (blendFrames <= 0 || currentPose.bonePoses.empty())
	{
		player.blending = false;
		player.blendFrame = 0;
		player.blendDurationFrames = 0;
		player.blendFromBonePoses.clear();
		player.blendFromRootOffset = Vector3::Zero;
		return;
	}

	player.blending = true;
	player.blendFrame = 0;
	player.blendDurationFrames = blendFrames;
	player.blendFromBonePoses = currentPose.bonePoses;
	player.blendFromRootOffset = player.visualRootOffset;
}

/// <summary>
/// MotionData ID が攻撃モーション用の保存領域を指しているかを判定する。
/// </summary>
/// <param name="motionDataId">確認する MotionData ID。</param>
/// <returns>Attack/ から始まる攻撃モーションの場合は true。</returns>
bool MotionSystem::IsAttackMotionDataId(const std::string& motionDataId)
{
	return motionDataId.rfind("Attack/", 0) == 0;
}

/// <summary>
/// 指定 ActionState が攻撃中か確認する。
/// </summary>
/// <param name="actionState">判定する PlayerActionState。</param>
/// <returns>地上攻撃または空中攻撃なら true。</returns>
bool MotionSystem::IsAttackActionState(PlayerActionState actionState)
{
	return actionState == PlayerActionState::GroundAttack
		|| actionState == PlayerActionState::AirAttack;
}




/// <summary>MotionPlayerComponent が指定する MotionData を読み込み、現在フレームの姿勢を反映する。</summary>
/// <param name="pose">変更する姿勢 Component。
/// 反映先の姿勢。</param>
/// <param name="player">再生中モーション ID と現在フレームを持つ Component。
/// 再生対象と現在フレーム。</param>
/// <param name="model">ボーン名検索と bind pose 取得に使う ModelResource。
/// 対象モデル。</param>
/// <param name="actionBase">行動用の基準姿勢。通常モーションでは指定しない。</param>
/// <returns>MotionData を姿勢へ反映できた場合は true。
/// モーションを取得して姿勢へ反映できた場合true。</returns>
/// <remarks>現在フレームの姿勢を反映し、攻撃では地上・空中別の基準姿勢へ前後を補間する。</remarks>
/// <param name="swapThrowExit">投げ側の解除時に向きが反転する場合はtrue。</param>
/// <param name="throwMirrored">成立中の投げ姿勢を鏡映する場合はtrue。</param>
bool MotionSystem::ApplyMotionPlayer(
	SkeletonPoseComponent& pose,
	MotionPlayerComponent& player,
	const ModelResource& model, std::optional<AttackUsableState> actionBase,
	bool swapThrowExit, bool throwMirrored)
{
	if (player.motionDataId.empty())
	{
		return false;
	}

	const MotionData* motion = MotionDataManager::GetMotionData(player.motionDataId);
	if (!motion)
	{
		return false;
	}

	// 攻撃の基準姿勢か、遷移元の姿勢を用意する。
	SkeletonPose idleBasePose;
	SkeletonPose transitionBasePose;
	const SkeletonPose* basePose = nullptr;
	if (actionBase)
	{
		const MotionData* idleMotion = MotionDataManager::GetMotionData(MotionPose::GetAttackBaseMotionId(*actionBase));
		if (idleMotion)
		{
			MotionPose::ApplyMotionData(idleBasePose, *idleMotion, 0, model);
			basePose = &idleBasePose;
		}
	}
	else if (player.blending && player.blendFromBonePoses.size() == pose.bonePoses.size())
	{
		transitionBasePose.bonePoses = player.blendFromBonePoses;
		basePose = &transitionBasePose;
	}

	// 解除後の表示姿勢を、投げ中の本体回転と鏡映の下で同じ向きに見える姿勢へ戻す。
	SkeletonPose throwEndPose;
	const bool hasFinalKey = swapThrowExit && std::any_of(motion->boneTracks.begin(), motion->boneTracks.end(),
		[motion](const MotionBoneTrackData& track)
		{
			return !track.keyframes.empty() && track.keyframes.back().frame == motion->totalFrames - 1;
		});
	if (swapThrowExit && !hasFinalKey && basePose && actionBase)
	{
		SkeletonPose exitPose = idleBasePose;
		if (!throwMirrored)
		{
			MotionPose::MirrorPose(idleBasePose, exitPose, model);
		}

		// 入れ替え後の腰を、投げ中の本体に対する親ローカル姿勢へ変換する。
		const int waist = MotionSkeleton::FindModelBoneIndex(model, "Waist");
		MotionPose::UpdateSkinningMatrices(exitPose, model);
		BonePose localWaist;
		Matrix targetWaist;
		const Matrix turn = Matrix::CreateRotationY(XM_PI);
		if (MotionPose::GetBoneWorldMatrix(exitPose, waist, turn, targetWaist)
			&& MotionPose::WorldToLocalPose(exitPose, model, waist, Matrix::Identity, targetWaist, localWaist))
		{
			exitPose.bonePoses[waist] = localWaist;

			// 投げ中の描画で鏡映される場合は、補間先を保存キーと同じ側に戻す。
			if (throwMirrored)
			{
				MotionPose::MirrorPose(exitPose, throwEndPose, model);
			}
			else
			{
				throwEndPose = std::move(exitPose);
			}
		}
	}

	MotionPose::ApplyMotionData(pose, *motion, player.currentFrame, model, basePose, actionBase.has_value(),
		throwEndPose.bonePoses.empty() ? nullptr : &throwEndPose);
	// 汎用モーションの描画用オフセットを読み取る。
	const Vector3 targetRootOffset = actionBase || IsAttackMotionDataId(player.motionDataId)
		? Vector3::Zero
		: SampleRootOffset(*motion, player.currentFrame);
	player.visualRootOffset = targetRootOffset;
	if (player.blending)
	{
		// 姿勢と描画オフセットを遷移元から補間する。
		const float blendRate = std::clamp(
			static_cast<float>(player.blendFrame + 1) / static_cast<float>(player.blendDurationFrames),
			0.0f,
			1.0f);
		player.visualRootOffset = Vector3::Lerp(player.blendFromRootOffset, targetRootOffset, blendRate);
		BlendBonePoses(pose, player.blendFromBonePoses, player.blendFrame, player.blendDurationFrames);
		++player.blendFrame;
		if (player.blendFrame >= player.blendDurationFrames)
		{
			player.blending = false;
			player.blendFrame = 0;
			player.blendDurationFrames = 0;
			player.blendFromBonePoses.clear();
			player.blendFromRootOffset = Vector3::Zero;
		}
	}

	if (player.playing)
	{
		AdvanceMotionFrame(player, *motion);
	}
	return true;
}




/// <summary>
/// MotionData の全身見た目オフセットキーから、指定フレームの描画用オフセットを補間する。
/// </summary>
/// <param name="motion">参照する MotionData。</param>
/// <param name="frame">取得する 0 始まりフレーム。</param>
/// <returns>Transform には反映しない、モデル描画だけに使うオフセット。</returns>
Vector3 MotionSystem::SampleRootOffset(const MotionData& motion, int frame)
{
	if (motion.rootOffsetKeys.empty())
	{
		return Vector3::Zero;
	}

	const int clampedTotalFrames = std::max(1, motion.totalFrames);
	if (motion.looping)
	{
		frame %= clampedTotalFrames;
		if (frame < 0)
		{
			frame += clampedTotalFrames;
		}
	}

	// 指定フレームの前後の移動キーを探す。
	auto [previousKey, nextKey] = KeyframeSearch::FindNeighbors(motion.rootOffsetKeys, frame);

	// 先頭キーまではゼロから補間する。
	if (!previousKey && nextKey)
	{
		if (nextKey->frame <= 0)
		{
			return nextKey->offset;
		}

		const float t = std::clamp(
			static_cast<float>(frame) / static_cast<float>(nextKey->frame),
			0.0f,
			1.0f);
		return Vector3::Lerp(Vector3::Zero, nextKey->offset, t);
	}
	// ループ末尾は先頭キーへ補間する。
	if (motion.looping && previousKey && !nextKey)
	{
		const MotionRootOffsetKeyData& firstKey = motion.rootOffsetKeys.front();
		int frameSpan = (clampedTotalFrames - previousKey->frame) + firstKey.frame;
		int frameOffset = frame - previousKey->frame;
		if (frameSpan <= 0)
		{
			return previousKey->offset;
		}

		const float t = std::clamp(
			static_cast<float>(frameOffset) / static_cast<float>(frameSpan),
			0.0f,
			1.0f);
		return Vector3::Lerp(previousKey->offset, firstKey.offset, t);
	}
	// 非ループの末尾は最後の値を保持する。
	if (previousKey && !nextKey)
	{
		return previousKey->offset;
	}
	// 前後のキーの間を補間する。
	if (previousKey && nextKey && previousKey->frame != nextKey->frame)
	{
		int frameSpan = nextKey->frame - previousKey->frame;
		int frameOffset = frame - previousKey->frame;
		if (motion.looping && nextKey->frame < previousKey->frame)
		{
			frameSpan = (clampedTotalFrames - previousKey->frame) + nextKey->frame;
			frameOffset = frame >= previousKey->frame
				? frame - previousKey->frame
				: (clampedTotalFrames - previousKey->frame) + frame;
		}

		const float t = frameSpan > 0
			? std::clamp(static_cast<float>(frameOffset) / static_cast<float>(frameSpan), 0.0f, 1.0f)
			: 0.0f;
		return Vector3::Lerp(previousKey->offset, nextKey->offset, t);
	}
	if (previousKey)
	{
		return previousKey->offset;
	}

	return Vector3::Zero;
}

/// <summary>投げの描画用Zを補間し、拘束の最終フレームでゼロに戻す。</summary>
/// <param name="motion">役別のモーション。</param>
/// <param name="frame">内部フレーム。</param>
/// <param name="totalFrames">この役の再生尺。</param>
/// <returns>モデルと影に加えるZ。</returns>
float MotionSystem::SampleThrowDepth(const MotionData& motion, int frame, int totalFrames)
{
	const int end = totalFrames - 1;
	if (frame < 0 || frame >= end)
	{
		return 0.0f;
	}

	auto [previous, next] = KeyframeSearch::FindNeighbors(motion.rootOffsetKeys, frame);
	const int start = previous ? previous->frame : 0;
	const float from = previous ? previous->offset.z : 0.0f;
	// 最終フレームより先のキーは使わず、終端をゼロとして補間する。
	const bool useNext = next && next->frame < end;
	const int finish = useNext ? next->frame : end;
	const float to = useNext ? next->offset.z : 0.0f;
	if (finish <= start)
	{
		return from;
	}

	const float rate = static_cast<float>(frame - start) / static_cast<float>(finish - start);
	return std::lerp(from, to, rate);
}

/// <summary>
/// 遷移先として計算済みの姿勢を、遷移直前姿勢から指定フレーム数で補間する。
/// </summary>
/// <param name="targetPose">遷移先姿勢が入っている SkeletonPoseComponent。ここへブレンド後姿勢を書き戻す。</param>
/// <param name="blendFromBonePoses">遷移直前に画面へ出ていたボーン姿勢配列。</param>
/// <param name="blendFrame">ブレンド開始からの経過フレーム。</param>
/// <param name="blendDurationFrames">ブレンドに使う総フレーム数。</param>
void MotionSystem::BlendBonePoses(
	SkeletonPoseComponent& targetPose,
	const std::vector<BonePose>& blendFromBonePoses,
	int blendFrame,
	int blendDurationFrames)
{
	if (blendDurationFrames <= 0 || blendFromBonePoses.size() != targetPose.bonePoses.size())
	{
		return;
	}

	// ブレンドの進行率を0～1でクランプ
	const float blendRate = std::clamp(
		static_cast<float>(blendFrame + 1) / static_cast<float>(blendDurationFrames), 0.0f, 1.0f);

	// 全てのボーン分計算
	for (size_t boneIndex = 0; boneIndex < targetPose.bonePoses.size(); ++boneIndex)
	{
		// 遷移先の姿勢
		BonePose& target = targetPose.bonePoses[boneIndex];
		// 遷移前の姿勢
		const BonePose& from = blendFromBonePoses[boneIndex];

		// 位置は線形、回転はスラープで補完
		target.localPosition = Vector3::Lerp(from.localPosition, target.localPosition, blendRate);
		target.localRotation = Quaternion::Slerp(from.localRotation, target.localRotation, blendRate);
		target.localRotation.Normalize();
		target.localScale = Vector3::Lerp(from.localScale, target.localScale, blendRate);
	}
}

/// <summary>
/// MotionData の総フレームとループ設定を見て、次フレームの再生位置へ進める。
/// </summary>
/// <param name="player">再生フレームを更新する MotionPlayerComponent。</param>
/// <param name="motion">総フレームとループ設定を持つ MotionData。</param>
void MotionSystem::AdvanceMotionFrame(MotionPlayerComponent& player, const MotionData& motion)
{
	const int totalFrames = std::max(1, motion.totalFrames);
	player.currentFrame += 1;

	if (player.currentFrame < totalFrames)
	{
		return;
	}

	if (!player.holdFinalFrame && (player.looping || motion.looping))
	{
		player.currentFrame = 0;
	}
	else
	{
		player.currentFrame = totalFrames - 1;
		player.playing = false;
	}
}

/// <summary>
/// GPU スキニング確認用に、右腕系ボーンへ小さなフレームベース回転を与える。
/// </summary>
/// <param name="pose">変更する姿勢 Component。</param>
/// <param name="model">右腕ボーン名を検索する ModelResource。</param>
void MotionSystem::ApplyDebugPose(SkeletonPoseComponent& pose, const ModelResource& model)
{
	MotionPose::ResetPoseToBindPose(pose, model);

	const std::vector<std::string> rightArmCandidates =
	{
		"mixamorig:RightArm",
		"RightArm",
		"mixamorig:RightForeArm",
		"RightForeArm",
	};

	int targetBoneIndex = -1;
	for (const std::string& boneName : rightArmCandidates)
	{
		targetBoneIndex = model.FindBoneIndex(boneName);
		if (targetBoneIndex >= 0)
		{
			break;
		}
	}

	if (targetBoneIndex < 0 || static_cast<size_t>(targetBoneIndex) >= pose.bonePoses.size())
	{
		return;
	}

	pose.debugPoseFrame = (pose.debugPoseFrame + 1) % 360;

	const float angleDegrees = std::sin(static_cast<float>(pose.debugPoseFrame) * 0.08f) * 35.0f;
	const Quaternion addRotation = Quaternion::CreateFromYawPitchRoll(
		0.0f,
		0.0f,
		XMConvertToRadians(angleDegrees));

	// bind pose から毎フレーム作り直すことで、仮ポーズの回転が累積して破綻しないようにする。
	BonePose& bonePose = pose.bonePoses[targetBoneIndex];
	bonePose.localRotation = bonePose.localRotation * addRotation;
	bonePose.localRotation.Normalize();
}
