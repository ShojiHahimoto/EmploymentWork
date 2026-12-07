#pragma once

#include "Component/Component.h"
#include "Data/CharacterData.h"

/// <summary>
/// 対戦中の System が参照するキャラクター基本パラメータ。
/// </summary>
struct CharacterParameterComponent : public Component
{
	// 生成時にキャラクターデータからコピーする、この個体の基本性能。
	CharacterParameterData parameter;
};
