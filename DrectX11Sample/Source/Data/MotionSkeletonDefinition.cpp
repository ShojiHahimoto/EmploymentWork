#include "Data/MotionSkeletonDefinition.h"

#include "Resource/ModelResource.h"

#include <algorithm>
#include <string>

namespace
{
	/// <summary>
	/// 内部値と編集UI表示値の符号をそのままにする。
	/// </summary>
	/// <returns>全軸 +1 の符号。</returns>
	DirectX::SimpleMath::Vector3 SameEditorRotationSign()
	{
		return DirectX::SimpleMath::Vector3::One;
	}

	/// <summary>
	/// 左側部位を右側と同じ数値で対称編集しやすくする符号を返す。
	/// </summary>
	/// <returns>Xは同値、Y/Zは反転する符号。</returns>
	DirectX::SimpleMath::Vector3 LeftSideEditorRotationSign()
	{
		return DirectX::SimpleMath::Vector3(1.0f, -1.0f, -1.0f);
	}

	const std::array<MotionBodyPartDefinition, MotionBodyPartCount> BodyPartDefinitions =
	{
		MotionBodyPartDefinition
		{
			MotionBodyPart::Head,
			"Head",
			MotionBodyPart::Spine,
			{ "mixamorig:Head", "Head", "", "" },
			SameEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::Spine,
			"Spine",
			MotionBodyPart::Waist,
			{ "mixamorig:Spine", "mixamorig:Spine1", "Spine", "" },
			SameEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::Waist,
			"Waist",
			MotionBodyPart::None,
			{ "mixamorig:Hips", "Hips", "", "" },
			SameEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::RShoulder,
			"RShoulder",
			MotionBodyPart::Spine,
			{ "mixamorig:RightArm", "RightArm", "mixamorig:RightShoulder", "" },
			SameEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::LShoulder,
			"LShoulder",
			MotionBodyPart::Spine,
			{ "mixamorig:LeftArm", "LeftArm", "mixamorig:LeftShoulder", "" },
			LeftSideEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::RElbow,
			"RElbow",
			MotionBodyPart::RShoulder,
			{ "mixamorig:RightForeArm", "RightForeArm", "", "" },
			SameEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::LElbow,
			"LElbow",
			MotionBodyPart::LShoulder,
			{ "mixamorig:LeftForeArm", "LeftForeArm", "", "" },
			LeftSideEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::RHand,
			"RHand",
			MotionBodyPart::RElbow,
			{ "mixamorig:RightHand", "RightHand", "", "" },
			SameEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::LHand,
			"LHand",
			MotionBodyPart::LElbow,
			{ "mixamorig:LeftHand", "LeftHand", "", "" },
			LeftSideEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::RHipjoint,
			"RHipjoint",
			MotionBodyPart::Waist,
			{ "mixamorig:RightUpLeg", "RightUpLeg", "", "" },
			SameEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::LHipjoint,
			"LHipjoint",
			MotionBodyPart::Waist,
			{ "mixamorig:LeftUpLeg", "LeftUpLeg", "", "" },
			LeftSideEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::RKnees,
			"RKnees",
			MotionBodyPart::RHipjoint,
			{ "mixamorig:RightLeg", "RightLeg", "", "" },
			SameEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::LKnees,
			"LKnees",
			MotionBodyPart::LHipjoint,
			{ "mixamorig:LeftLeg", "LeftLeg", "", "" },
			LeftSideEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::RFeet,
			"RFeet",
			MotionBodyPart::RKnees,
			{ "mixamorig:RightFoot", "RightFoot", "", "" },
			SameEditorRotationSign()
		},
		MotionBodyPartDefinition
		{
			MotionBodyPart::LFeet,
			"LFeet",
			MotionBodyPart::LKnees,
			{ "mixamorig:LeftFoot", "LeftFoot", "", "" },
			LeftSideEditorRotationSign()
		}
	};
}

namespace MotionSkeleton
{
	MotionPoseRotationLimit GetPoseRotationLimit(MotionBodyPart part)
	{
		using Part = MotionBodyPart;
		// Mixamoの基準骨軸Yを長軸とする。X/Zはswing回転ベクトルの成分。
		// Tポーズ基準なので、人体の腕を下げた中立姿勢の角度を直接代入しない。
		// 肩は広めの円錐、前腕は屈曲と回内外を分離。値は編集用で医療的な限界ではない。
		switch (part)
		{
		case Part::RShoulder: case Part::LShoulder:
			return {true, {-170,-130,-170}, {170,130,170}, 175};
		case Part::RHipjoint: case Part::LHipjoint:
			return {true, {-155,-100,-110}, {115,100,110}, 165};
		case Part::RElbow:
			return {true, {-15,-110,-170}, {15,110,0}, 175};
		case Part::LElbow:
			return {true, {-15,-110,0}, {15,110,170}, 175};
		case Part::RKnees: case Part::LKnees:
			return {true, {0,-25,-10}, {165,25,10}, 170};
		case Part::RHand: case Part::LHand:
			return {true, {-100,-100,-60}, {100,100,60}, 120};
		case Part::RFeet: case Part::LFeet:
			return {true, {-85,-65,-50}, {85,65,50}, 100};
		case Part::Head:
			return {true, {-70,-90,-55}, {70,90,55}, 100};
		case Part::Spine:
			return {true, {-55,-70,-55}, {55,70,55}, 85};
		default: return {};
		}
	}

	const std::array<MotionBodyPartDefinition, MotionBodyPartCount>& GetBodyPartDefinitions()
	{
		return BodyPartDefinitions;
	}

	const MotionBodyPartDefinition& GetBodyPartDefinition(int index)
	{
		const int clampedIndex = std::clamp(index, 0, MotionBodyPartCount - 1);
		return BodyPartDefinitions[static_cast<size_t>(clampedIndex)];
	}

	const char* GetBodyPartName(int index)
	{
		return GetBodyPartDefinition(index).editorName;
	}

	DirectX::SimpleMath::Vector3 GetEditorRotationSign(int index)
	{
		return GetBodyPartDefinition(index).editorRotationSign;
	}

	int FindBodyPartIndex(std::string_view name)
	{
		for (int index = 0; index < MotionBodyPartCount; ++index)
		{
			const MotionBodyPartDefinition& definition = BodyPartDefinitions[static_cast<size_t>(index)];
			if (name == definition.editorName)
			{
				return index;
			}

			for (const char* modelBoneName : definition.modelBoneNames)
			{
				if (modelBoneName[0] != '\0' && name == modelBoneName)
				{
					return index;
				}
			}
		}

		return -1;
	}

	int FindModelBoneIndex(const ModelResource& model, std::string_view motionBoneName)
	{
		// 指定名がモデルの実ボーン名と一致する場合は、そのボーンを優先する。
		const int directBoneIndex = model.FindBoneIndex(std::string(motionBoneName));
		if (directBoneIndex >= 0)
		{
			return directBoneIndex;
		}

		// 標準部位へ変換できる場合は、モデルに存在する最初の候補を選ぶ。
		const int bodyPartIndex = FindBodyPartIndex(motionBoneName);
		if (bodyPartIndex < 0)
		{
			return -1;
		}

		const MotionBodyPartDefinition& definition = BodyPartDefinitions[static_cast<size_t>(bodyPartIndex)];
		for (const char* modelBoneName : definition.modelBoneNames)
		{
			if (!modelBoneName || modelBoneName[0] == '\0')
			{
				continue;
			}

			const int aliasedBoneIndex = model.FindBoneIndex(modelBoneName);
			if (aliasedBoneIndex >= 0)
			{
				return aliasedBoneIndex;
			}
		}

		return -1;
	}
}
