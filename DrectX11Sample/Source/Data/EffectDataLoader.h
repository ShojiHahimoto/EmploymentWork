#pragma once

#include "Data/EffectData.h"

#include <memory>
#include <string>
#include <unordered_map>

class EffectDataLoader
{
public:
	/// <summary>指定 EffectData ID に対応する JSON を読み込む。</summary>
	/// <param name="effectDataId">assets/EffectData 配下のエフェクト ID。</param>
	/// <param name="outEffectData">読み込んだエフェクトデータの書き込み先。</param>
	/// <returns>読み込みに成功した場合は true。</returns>
	static bool LoadEffectData(const std::string& effectDataId, EffectData& outEffectData);
};

class EffectDataManager
{
public:
	/// <summary>現在のシーンが準備したエフェクト定義を取得する。</summary>
	/// <param name="effectDataId">参照するエフェクトID。</param>
	/// <returns>定義が存在しない場合はnullptr。</returns>
	static const EffectData* GetEffectData(const std::string& effectDataId);
};
