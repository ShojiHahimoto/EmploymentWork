#include "Controller/TitlePresentationController.h"
#include "Component/ModelComponent.h"
#include "Component/MotionPlayerComponent.h"
#include "Component/SkeletonPoseComponent.h"
#include "Core/Debugger.h"
#include "Data/CharacterDataLoader.h"
#include "Data/JsonValue.h"
#include "Resource/ModelResource.h"
#include "System/MotionSystem.h"
#include "System/SpawnDestroySystem.h"
#include "System/TransformSystem.h"
#include <DirectXMath.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>

using namespace DirectX::SimpleMath;

PreparedTitlePresentation TitlePresentationController::Prepare()
{
	PreparedTitlePresentation result;
	// 実行時と開発時の両方の素材ディレクトリから設定を探す。
	std::ifstream stream("assets/TitlePresentation.json", std::ios::binary);
	if (!stream)
	{
		stream.open("DrectX11Sample/assets/TitlePresentation.json", std::ios::binary);
	}

	std::string text((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
	if (text.starts_with("\xEF\xBB\xBF"))
	{
		text.erase(0, 3);
	}

	// 読み込んだ設定を解析し、形式が違う場合は既定設定を返す。
	JsonValue settings;
	std::string error;
	if (!JsonParser::Parse(text, settings, error) || !settings.IsObject())
	{
		DebugLog("[Title] Invalid presentation settings: ", error);

		return result;
	}

	// 有効な待機秒数を固定60fpsのフレーム数に換算する。
	const auto *interval = settings.Find("waitSeconds");
	if (interval && interval->IsNumber() && std::isfinite(interval->AsNumber()))
	{
		result.waitFrames = static_cast<int>(std::round(std::clamp(interval->AsNumber(), 0.0, 3600.0) * 60));
	}

	// 設定順に技を読み、読み込みに成功した技だけを展示リストへ追加する。
	const auto *attacks = settings.Find("attackDataIds");
	if (attacks && attacks->IsArray())
	{
		for (const auto &id : attacks->AsArray())
		{
			if (id.IsString() && !id.AsString().empty())
			{
				AttackData attack;
				if (CharacterDataLoader::LoadAttackData(id.AsString(), attack))
				{
					result.attacks.push_back(std::move(attack));
				}
			}
		}
	}

	return result;
}

void TitlePresentationController::Enter(World &world, const PreparedTitlePresentation &prepared,
										std::shared_ptr<const CharacterData> character)
{
	// 周回角度と再生順をリセットし、ロード済みの設定を採用する。
	angle = 0.0f;
	elapsedWaitFrames = 0;
	nextAttackIndex = 0;
	attackPlaying = false;
	waitFrames = prepared.waitFrames;
	attacks = prepared.attacks;

	// 展示位置にモデルを生成し、待機の先頭姿勢を確定する。
	world.RequestSpawn(SpawnType::DebugPlayer, "TitleCharacter", Vector3(0, 0, 8), Vector3::Zero, "",
					   std::move(character));
	SpawnDestroySystem::Update(world);
	StartMotion(world, "Common/Idle");
	MotionSystem::Update(world, false);
	TransformSystem::UpdateWorldTransforms(world.GetGameObjects());

	// 待機の先頭姿勢から、演出中に共通で使う床基準を求める。
	neutralFloorY = 0.0f;
	for (const auto& object : world.GetGameObjects())
	{
		const auto* pose = world.GetComponent<SkeletonPoseComponent>(object.id);
		const auto* component = world.GetComponent<ModelComponent>(object.id);
		const auto* transform = world.GetTransform(object.id);
		const auto* player = world.GetComponent<MotionPlayerComponent>(object.id);
		if (!pose || !pose->initialized || !component || !transform || !player)
		{
			continue;
		}

		if (const auto* model = ModelResourceManager::GetModel(component->resourceKey))
		{
			const Matrix modelWorld = TransformSystem::GetWorldMatrix(*transform)
				* Matrix::CreateTranslation(player->visualRootOffset);
			neutralFloorY = -model->GetLowestPointY(modelWorld, &pose->skinningMatrices);
			break;
		}
	}
}

bool TitlePresentationController::StartMotion(World &world, const std::string &motionId)
{
	const auto *motion = MotionDataManager::GetMotionData(motionId);
	if (!motion)
	{
		DebugLog("[Title] Motion load failed: ", motionId);
		return false;
	}

	// 再生できる展示オブジェクトを見つけ、前のフレームとブレンド状態を引き継がずに開始する。
	for (auto &object : world.GetGameObjects())
	{
		auto *player = world.GetComponent<MotionPlayerComponent>(object.id);
		if (!player)
		{
			continue;
		}

		player->motionDataId = motionId;
		player->currentFrame = 0;
		player->playing = true;
		player->looping = false;
		player->stateDriven = false;
		player->blending = false;
		player->blendFromBonePoses.clear();
		player->visualRootOffset = Vector3::Zero;
		attackFramesRemaining = std::max(1, motion->totalFrames);
		return true;
	}

	return false;
}

void TitlePresentationController::Update(World &world)
{
	// カメラを周回させ、攻撃の残り時間が尽きたら待機へ戻す。
	angle = std::fmod(angle + OrbitRadiansPerFrame, DirectX::XM_2PI);
	if (attackPlaying)
	{
		if (attackFramesRemaining <= 0)
		{
			attackPlaying = false;
			elapsedWaitFrames = 0;
			StartMotion(world, "Common/Idle");
		}
	}
	else if (!attacks.empty() && ++elapsedWaitFrames >= waitFrames)
	{
		elapsedWaitFrames = 0;
		// 壊れた設定で停止しないよう、一巡以内で再生可能な技を探す。
		for (size_t attempt = 0; attempt < attacks.size(); ++attempt)
		{
			const auto &attack = attacks[nextAttackIndex];
			nextAttackIndex = (nextAttackIndex + 1) % attacks.size();
			if (StartMotion(world, attack.motionDataId))
			{
				currentAttack = attack;
				attackPlaying = true;
				break;
			}

			DebugLog("[Title] Attack unavailable: ", attack.attackDataId);
		}
	}

	// 確定した再生対象の姿勢を更新し、攻撃中なら残り時間を1フレーム進める。
	MotionSystem::Update(world, false, attackPlaying ? &currentAttack : nullptr);
	if (attackPlaying)
	{
		--attackFramesRemaining;
	}

	TransformSystem::UpdateWorldTransforms(world.GetGameObjects());
}

void TitlePresentationController::Draw(World &world, Renderer &renderer, int width, int height) const
{

	using namespace DirectX;
	using namespace DirectX::SimpleMath;
	if (width <= 0 || height <= 0)
	{
		return;
	}
	// 展示位置を注視する周回カメラのビュー・投影行列を設定する。
	const Vector3 target(0, TargetHeight, 8);
	const Vector3 eye =
		target + Vector3(std::sin(angle) * OrbitRadius, CameraHeightAboveTarget, -std::cos(angle) * OrbitRadius);
	Matrix view, projection;
	XMStoreFloat4x4(&view, XMMatrixLookAtLH(XMLoadFloat3(&eye), XMLoadFloat3(&target), XMVectorSet(0, 1, 0, 0)));
	XMStoreFloat4x4(&projection, XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), static_cast<float>(width) / height,
														  0.1f, 200.0f));
	renderer.SetViewProjection(view, projection);
	// モデル本体と影で共用する描画変換を集める。
	std::vector<Renderer::ShadowCaster> casters;
	for (auto &object : world.GetGameObjects())
	{
		const auto *transform = world.GetTransform(object.id);
		const auto *component = world.GetComponent<ModelComponent>(object.id);
		if (!transform || !component)
		{
			continue;
		}
		const auto *model = ModelResourceManager::GetModel(component->resourceKey);
		const auto *pose = world.GetComponent<SkeletonPoseComponent>(object.id);
		if (model)
		{
			Matrix modelWorld = TransformSystem::GetWorldMatrix(*transform);
			const auto *player = world.GetComponent<MotionPlayerComponent>(object.id);
			if (player)
			{
				modelWorld *= Matrix::CreateTranslation(player->visualRootOffset);
			}

			// 基準の高さを適用し、今の姿勢が床に埋まる分だけ持ち上げる。
			const auto* skinning = pose && pose->initialized ? &pose->skinningMatrices : nullptr;
			if (player && skinning)
			{
				modelWorld._42 += neutralFloorY;
				modelWorld._42 -= std::min(0.0f, model->GetLowestPointY(modelWorld, skinning));
			}

			casters.push_back({model, modelWorld, skinning});
		}
	}

	// 影マップを先に生成し、影を受ける部屋、展示モデルの順に描く。
	renderer.DrawShadowMap(casters, Vector3(0, 5, 8), 98.0f);
	renderer.DrawTrainingRoomBackground(-30, 30, -25, 41, 32, 4, true);
	for (const auto& caster : casters)
	{
		renderer.DrawModel(*caster.model, caster.world, caster.skinningMatrices);
	}
}
