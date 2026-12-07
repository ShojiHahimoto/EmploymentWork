#pragma once

#include "Input/InputTypes.h"

#include <vector>

namespace Input
{
	// Win32 の仮想キーコードを、このプロジェクト内で扱いやすい名前にしたもの。
	// JSON 化する時は、この enum と文字列を相互変換する。
	enum class KeyboardKey : int
	{
		None = 0,

		A = 'A',
		B = 'B',
		C = 'C',
		D = 'D',
		E = 'E',
		F = 'F',
		G = 'G',
		H = 'H',
		I = 'I',
		J = 'J',
		K = 'K',
		L = 'L',
		M = 'M',
		N = 'N',
		O = 'O',
		P = 'P',
		Q = 'Q',
		R = 'R',
		S = 'S',
		T = 'T',
		U = 'U',
		V = 'V',
		W = 'W',
		X = 'X',
		Y = 'Y',
		Z = 'Z',

		Backspace = 0x08,
		Tab = 0x09,
		Down = 0x28,
		Enter = 0x0D,
		Escape = 0x1B,
		Left = 0x25,
		Right = 0x27,
		Space = 0x20,
		Up = 0x26
	};

	// XInput のボタンをプロジェクト内の Binding 用に表す。
	// JSON 化する時は KeyboardKey と同じく、文字列との相互変換を追加する。
	enum class GamepadButton : uint16_t
	{
		None = 0,

		DPadUp,
		DPadDown,
		DPadLeft,
		DPadRight,
		Start,
		Back,
		LeftThumb,
		RightThumb,
		LeftShoulder,
		RightShoulder,
		LeftTrigger,
		RightTrigger,
		A,
		B,
		X,
		Y
	};

	// 2D Axis として読むゲームパッド入力。
	// DPad は上下左右ボタンから Axis2D を作り、Stick はアナログ値を使う。
	enum class GamepadAxis2DSource : uint8_t
	{
		LeftStick,
		RightStick,
		DPad
	};

	// Binding がどの入力デバイスを読むかを表す。
	// 実際にどの Player へ渡すかは InputBinding::playerIndex で決める。
	enum class BindingDeviceType : uint8_t
	{
		Keyboard,
		Gamepad
	};

	struct KeyboardButtonBinding
	{
		// Button Action で見る単一キー。
		KeyboardKey key = KeyboardKey::None;
	};

	struct KeyboardAxis2DBinding
	{
		// 2軸入力でXを減らす左方向のキー。
		KeyboardKey negativeX = KeyboardKey::None;
		// 2軸入力でXを増やす右方向のキー。
		KeyboardKey positiveX = KeyboardKey::None;
		// 2軸入力でYを減らす下方向のキー。
		KeyboardKey negativeY = KeyboardKey::None;
		// 2軸入力でYを増やす上方向のキー。
		KeyboardKey positiveY = KeyboardKey::None;
	};

	struct GamepadButtonBinding
	{
		// XInput のコントローラー番号。0 が最初に認識されたゲームパッド。
		int gamepadIndex = 0;

		// Button Action で見る単一ボタン。
		GamepadButton button = GamepadButton::None;
	};

	struct GamepadAxis2DBinding
	{
		// XInput のコントローラー番号。1P/2P の割り当て変更時はここを書き換える。
		int gamepadIndex = 0;

		// 左スティック、右スティック、十字キーのどれから Axis2D を作るか。
		GamepadAxis2DSource source = GamepadAxis2DSource::LeftStick;

		// ボタンから軸を作る方式で、左方向に割り当てたボタン。
		GamepadButton negativeXButton = GamepadButton::DPadLeft;
		// ボタンから軸を作る方式で、右方向に割り当てたボタン。
		GamepadButton positiveXButton = GamepadButton::DPadRight;
		// ボタンから軸を作る方式で、下方向に割り当てたボタン。
		GamepadButton negativeYButton = GamepadButton::DPadDown;
		// ボタンから軸を作る方式で、上方向に割り当てたボタン。
		GamepadButton positiveYButton = GamepadButton::DPadUp;
	};

	struct InputBinding
	{
		// どの ActionMap 中で有効になる Binding か。
		InputActionMapId actionMap = InputActionMapId::Gameplay;

		// 具体キー入力をどの抽象 Action へ反映するか。
		InputActionId action = InputActionId::Move;

		// Button / Axis など、Action 値の型。
		InputValueType valueType = InputValueType::Button;

		// 入力元デバイス。
		BindingDeviceType deviceType = BindingDeviceType::Keyboard;

		// どの PlayerInputState に反映するか。
		int playerIndex = 0;

		// キーボードの単一キーからボタン値を作る割り当て。
		KeyboardButtonBinding keyboardButton;
		// キーボードの方向キーから2軸値を作る割り当て。
		KeyboardAxis2DBinding keyboardAxis2D;
		// パッドの単一ボタンからボタン値を作る割り当て。
		GamepadButtonBinding gamepadButton;
		// パッドのスティックまたは方向ボタンから2軸値を作る割り当て。
		GamepadAxis2DBinding gamepadAxis2D;
	};

	struct InputSettings
	{
		// scalar / axis を「入力あり」とみなすしきい値。
		float buttonThreshold = 0.5f;

		// ゲームパッドのスティックを無入力扱いにする中央付近のしきい値。
		float axisDeadZone = 0.25f;
	};

	/// <summary>キーボードとパッドの既定の入力割り当てを作る。</summary>
	/// <returns>対戦操作と共通UIの入力割り当て。</returns>
	std::vector<InputBinding> CreateDefaultInputBindings();
}
