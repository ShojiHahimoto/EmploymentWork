#pragma once

#include "Component/SkeletonPoseComponent.h"
#include "Customize/MotionPose.h"
#include "Component/MotionPlayerComponent.h"
#include "Core/GameObject.h"
#include "Data/AttackData.h"
#include <optional>
#include "Data/MotionData.h"
#include "Resource/ModelResource.h"

#include <SimpleMath.h>

#include <string>

class World;
struct CharacterAttackDataComponent;
struct HitBoxComponent;
struct StateComponent;

/// <summary>
/// ModelResource のボーン情報と GameObject ごとの姿勢 Component から、描画用スキニング行列を作る。
/// </summary>
class MotionSystem
{
public:
	static void Update(World& world, bool syncState = true, const AttackData* presentationAttack = nullptr);
	static void EvaluateBattleFloor(World& world, bool predict, bool syncState = true);
	static DirectX::SimpleMath::Vector3 SampleRootOffset(const MotionData& motion, int frame);
	static float SampleThrowDepth(const MotionData& motion, int frame, int totalFrames);

private:
	static void UpdatePose(World& world, bool syncState, const AttackData* presentationAttack,
		bool measureFloor, bool predict);
	static void SyncMotionPlayerFromState(
		World& world,
		GameObjectId objectId,
		MotionPlayerComponent& player,
		const SkeletonPoseComponent& currentPose);
	static const CharacterAssignedAttackData* FindAssignedAttack(
		const CharacterAttackDataComponent* attackData,
		const std::string& attackSlotId);
	static const char* GetCommonMotionDataId(const StateComponent& state);
	static int GetMotionBlendFrames(PlayerActionState previousActionState, PlayerActionState nextActionState);
	static void StartMotionBlend(
		MotionPlayerComponent& player,
		const SkeletonPoseComponent& currentPose,
		PlayerActionState previousActionState,
		PlayerActionState nextActionState);
	static bool IsAttackMotionDataId(const std::string& motionDataId);
	static bool IsAttackActionState(PlayerActionState actionState);
	static bool ApplyMotionPlayer(SkeletonPoseComponent& pose, MotionPlayerComponent& player,
		const ModelResource& model, std::optional<AttackUsableState> actionBase,
		bool swapThrowExit = false, bool throwMirrored = false);

	static void BlendBonePoses(
		SkeletonPoseComponent& targetPose,
		const std::vector<BonePose>& blendFromBonePoses,
		int blendFrame,
		int blendDurationFrames);
	static void AdvanceMotionFrame(MotionPlayerComponent& player, const MotionData& motion);
	static void ApplyDebugPose(SkeletonPoseComponent& pose, const ModelResource& model);
};
