#pragma once

#include "Component/Component.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// GameObject を直接ポインタで参照しないための識別子。
using GameObjectId = uint32_t;

// 0 は「存在しない GameObject」を表す予約値。
// 実際に生成する GameObjectId は 1 以上にする。
constexpr GameObjectId INVALID_GAME_OBJECT_ID = 0;

enum class GameObjectTag
{
	None,
	Player,
	Camera,
	Stage,
	UI,
	Effect,
	Debug,
};

struct GameObject
{
	// Worldが付与する識別子。他のオブジェクトからはこのIDで参照する。
	GameObjectId id = INVALID_GAME_OBJECT_ID;
	// デバッグ表示やログで使う名前。
	std::string name;
	// システムが処理対象を選別するための分類。
	GameObjectTag tag = GameObjectTag::None;
	// Worldが登録・取得を仲介する、このオブジェクトのコンポーネント群。
	std::vector<std::unique_ptr<Component>> components;
};
