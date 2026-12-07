#pragma once

#include "Input/InputBindings.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace BattleSetup
{
	constexpr int CharacterSlotCount = 12;
	constexpr const char* CharacterDataRootPath = "assets/CharacterData";

	enum class InputDeviceKind : uint8_t
	{
		Keyboard,
		Gamepad
	};

	struct InputDeviceAssignment
	{
		// 対戦枠で使うキーボードまたはパッドの種別。
		InputDeviceKind kind = InputDeviceKind::Keyboard;
		// パッド選択時のXInput番号。キーボードでは-1を使う。
		int gamepadIndex = -1;
	};

	struct KeyboardKeyConfig
	{
		// キーボードは上下左右を独立キーとして保持し、Move Axis2D に変換する。
		// 左方向を入力する操作。
		Input::KeyboardKey moveLeft = Input::KeyboardKey::A;
		// 右方向を入力する操作。
		Input::KeyboardKey moveRight = Input::KeyboardKey::D;
		// 下方向を入力する操作。
		Input::KeyboardKey moveDown = Input::KeyboardKey::S;
		// 上方向を入力する操作。
		Input::KeyboardKey moveUp = Input::KeyboardKey::W;
		// 攻撃Aを入力する操作。
		Input::KeyboardKey attackA = Input::KeyboardKey::H;
		// 攻撃Bを入力する操作。
		Input::KeyboardKey attackB = Input::KeyboardKey::J;
		// 攻撃Xを入力する操作。
		Input::KeyboardKey attackX = Input::KeyboardKey::Y;
		// 攻撃Yを入力する操作。
		Input::KeyboardKey attackY = Input::KeyboardKey::U;
		// 投げを入力する操作。
		Input::KeyboardKey throwButton = Input::KeyboardKey::O;
	};

	struct GamepadKeyConfig
	{
		// 十字方向もボタン扱いで保持する。左スティック入力は別途固定で併用する。
		// 左方向を入力する操作。
		Input::GamepadButton moveLeft = Input::GamepadButton::DPadLeft;
		// 右方向を入力する操作。
		Input::GamepadButton moveRight = Input::GamepadButton::DPadRight;
		// 下方向を入力する操作。
		Input::GamepadButton moveDown = Input::GamepadButton::DPadDown;
		// 上方向を入力する操作。
		Input::GamepadButton moveUp = Input::GamepadButton::DPadUp;
		// 攻撃Aを入力する操作。
		Input::GamepadButton attackA = Input::GamepadButton::A;
		// 攻撃Bを入力する操作。
		Input::GamepadButton attackB = Input::GamepadButton::B;
		// 攻撃Xを入力する操作。
		Input::GamepadButton attackX = Input::GamepadButton::X;
		// 攻撃Yを入力する操作。
		Input::GamepadButton attackY = Input::GamepadButton::Y;
		// 投げを入力する操作。
		Input::GamepadButton throwButton = Input::GamepadButton::RightShoulder;
	};

	struct PlayerSetup
	{
		// この対戦枠に割り当てる物理入力デバイス。
		InputDeviceAssignment device;
		// trueならCPU枠を使い、falseなら指定された物理デバイスを割り当てる。
		bool cpuControlled = false;
		// キャラクター選択で確定した0始まりの枠番号。
		int characterSlotIndex = 0;
		// 選択済みキャラクターの識別子。
		std::string characterId = "CharacterSlot00";
		// 選択済みキャラクターの読み込み先。
		std::string characterFolderPath = "assets/CharacterData/CharacterSlot00";
		// 選択したキーボード設定の保存用ID。
		std::string keyboardConfigId = "default_keyboard";
		// 選択したキーボード設定の表示名。
		std::string keyboardConfigName = "Default Keyboard";
		// 選択したパッド設定の保存用ID。
		std::string gamepadConfigId = "default_gamepad";
		// 選択したパッド設定の表示名。
		std::string gamepadConfigName = "Default Gamepad";
		// キーボードで対戦するときの操作割り当て。
		KeyboardKeyConfig keyboardConfig;
		// パッドで対戦するときの操作割り当て。
		GamepadKeyConfig gamepadConfig;
	};

	struct BattleSetupData
	{
		// 対戦枠順のデバイス・キャラクター・操作設定。
		std::array<PlayerSetup, Input::MaxPlayers> players = {};
	};

	/// <summary>キャラクタースロット番号から保存フォルダ名に使う ID を作る。</summary>
	/// <param name="slotIndex">キャラクタースロット番号。</param>
	/// <returns>CharacterSlot00 のような固定桁の ID。</returns>
	std::string BuildCharacterSlotId(int slotIndex);

	/// <summary>キャラクタースロット番号から CharacterData 保存フォルダパスを作る。</summary>
	/// <param name="slotIndex">キャラクタースロット番号。</param>
	/// <returns>assets/CharacterData 配下の対象フォルダパス。</returns>
	std::string BuildCharacterFolderPath(int slotIndex);

	/// <summary>開発用直行にも使う既定のバトル設定を作る。</summary>
	/// <returns>1P Keyboard、2P XInput Pad0、両者 CharacterSlot00 の設定。</returns>
	BattleSetupData CreateDefaultBattleSetupData();

	/// <summary>1P/2P に同じ物理デバイスが割り当てられていないか確認する。</summary>
	/// <param name="setupData">確認するバトル開始設定。</param>
	/// <returns>同一デバイスが重複していなければ true。</returns>
	bool AreDevicesUnique(const BattleSetupData& setupData);

	/// <summary>BattleSetupData から Gameplay 用 Binding を構築し、既定 UI Binding と合わせて返す。</summary>
	/// <param name="setupData">BattleScene に反映する入力設定。</param>
	/// <param name="enableTrainingReset">トレーニング用のリセット入力を登録する場合はtrue。</param>
	/// <returns>InputSystem に渡す Binding 配列。</returns>
	std::vector<Input::InputBinding> BuildInputBindings(const BattleSetupData& setupData, bool enableTrainingReset);
}
