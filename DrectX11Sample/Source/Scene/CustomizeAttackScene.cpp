#include "Scene/CustomizeAttackScene.h"

#include <utility>
#include "Manager/SceneLoadRequest.h"
#include "Data/ThrowData.h"

CustomizeAttackScene::CustomizeAttackScene(int initialWidth, int initialHeight, CustomizeAttackTarget target)
	: flowController(initialWidth, initialHeight, std::move(target))
{
}

void CustomizeAttackScene::Enter()
{
	flowController.Enter(loadWorker, saveWorker);
}

void CustomizeAttackScene::DescribeLoad(SceneLoadRequest &request) const
{
	request.bgmId = "BGM/BGM_CustomizeEditor_01_maou";
	request.uiImageIds = {"panel_flat_white", "button_primary_clean", "panel", "button", "button_primary",
						  "resource_panel", "resource_badge", "resource_track", "resource_fill",
						  "number_field", "checkbox_off", "checkbox_on", "label_background", "back", "reset",
						  "play", "pause", "previous", "next", "camera", "keyframe", "header", "playback_panel",
						  "playhead", "pencil", "up", "down", "motion", "header_accent", "phase_startup",
						  "phase_active", "phase_recovery", "section_accent", "undo", "redo", "rotate",
						  "translate", "add", "delete", "copy", "paste", "mirror", "preset_save",
						  "preset_load", "select_all", "deselect_all", "keyframe_movement"};
	request.motionIds = {"Common/Idle", "Common/Fall"};
	if (const auto* slot = std::get_if<CustomizeCommonMotionSlot>(&flowController.GetTarget()))
	{
		if (slot->name.starts_with("Throw/"))
		{
			request.optionalTextures.emplace_back("assets/model/Player_01/AlloyAtlas.gold.color.png");
		}
		else if ("Common/" + slot->name == ThrowData::AttackerMotionId)
		{
			request.motionIds.emplace_back(ThrowData::DefenderMotionId);
		}
		else if ("Common/" + slot->name == ThrowData::DefenderMotionId)
		{
			request.motionIds.emplace_back(ThrowData::AttackerMotionId);
		}
	}
	request.prepareScene = [target = flowController.GetTarget()]
	{
		auto draft = CustomizeAttackFlowController::PrepareDraft(target);
		PreparedSceneLoad result;
		result.apply = [draft = std::move(draft)](Scene &scene) mutable
		{
			static_cast<CustomizeAttackScene &>(scene).flowController.ApplyPreparedDraft(std::move(draft));
		};

		return result;
	};
}

void CustomizeAttackScene::Exit()
{
	flowController.Exit();
	world.Clear();
}

void CustomizeAttackScene::Update()
{
	flowController.Update();
}

void CustomizeAttackScene::Draw(Renderer &renderer)
{
	flowController.SetThrowPreviewTexture(FindSceneTexture("assets/model/Player_01/AlloyAtlas.gold.color.png"));
	flowController.DrawBackdrop(renderer);
	flowController.DrawPreview(renderer);
	flowController.DrawInterface(renderer);
}

void CustomizeAttackScene::OnResize(int newWidth, int newHeight)
{
	flowController.OnResize(newWidth, newHeight);
}

World &CustomizeAttackScene::GetWorld()
{
	return world;
}

const World &CustomizeAttackScene::GetWorld() const
{
	return world;
}
