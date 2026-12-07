#pragma once

#include "Data/BattleSetupData.h"
#include "Input/InputBindings.h"

#include <string>
#include <vector>

namespace Input
{
	struct NamedInputConfig
	{
		// ファイル名や内部参照に使う ID。ユーザー表示には configName を使う。
		std::string configId;
		// キーコンフィグ選択に表示する名前。
		std::string configName;
		// 読み込み・保存に使う割り当ての種別。
		BattleSetup::InputDeviceKind deviceKind = BattleSetup::InputDeviceKind::Keyboard;
		// キーボード用の移動・攻撃・投げの割り当て。
		BattleSetup::KeyboardKeyConfig keyboardConfig;
		// パッド用の移動・攻撃・投げの割り当て。
		BattleSetup::GamepadKeyConfig gamepadConfig;
		// 読み込み元または明示した保存先。空なら種別とIDから保存先を組み立てる。
		std::string filePath;
	};

	class InputConfigLoader
	{
	public:
		/// <summary>アクション割り当て一覧をJSONから読み込むための予約関数。</summary>
		/// <param name="path">読み込み元のJSONパス。</param>
		/// <param name="outBindings">読み込み結果の格納先。</param>
		/// <returns>現状は格納先を変更せずfalseを返す。</returns>
		static bool LoadBindingsFromJson(const std::string& path, std::vector<InputBinding>& outBindings);

		/// <summary>アクション割り当て一覧をJSONに保存するための予約関数。</summary>
		/// <param name="path">保存先のJSONパス。</param>
		/// <param name="bindings">保存するアクション割り当て。</param>
		/// <returns>現状はファイルを書き込まずfalseを返す。</returns>
		static bool SaveBindingsToJson(const std::string& path, const std::vector<InputBinding>& bindings);

		/// <summary>指定デバイス種別の保存済みキーコンフィグをすべて読み込む。</summary>
		/// <param name="deviceKind">Keyboard / Gamepad のどちらを読むか。</param>
		/// <returns>読み込めたキーコンフィグ配列。</returns>
		static std::vector<NamedInputConfig> LoadNamedInputConfigs(BattleSetup::InputDeviceKind deviceKind);

		/// <summary>名前付きキーコンフィグ JSON を保存する。</summary>
		/// <param name="config">保存するキーコンフィグ。</param>
		/// <returns>保存に成功した場合は true。</returns>
		static bool SaveNamedInputConfig(const NamedInputConfig& config);

		/// <summary>指定デバイス種別で未使用の configId を作る。</summary>
		/// <param name="deviceKind">Keyboard / Gamepad のどちら用に作るか。</param>
		/// <returns>保存ファイル名に使える configId。</returns>
		static std::string GenerateNextConfigId(BattleSetup::InputDeviceKind deviceKind);

		/// <summary>configId から保存先 JSON パスを作る。</summary>
		/// <param name="deviceKind">Keyboard / Gamepad のどちら用か。</param>
		/// <param name="configId">保存ファイル名に使う ID。</param>
		/// <returns>assets/InputConfig 配下の保存先パス。</returns>
		static std::string BuildConfigFilePath(BattleSetup::InputDeviceKind deviceKind, const std::string& configId);
	};
}
