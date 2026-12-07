#pragma once

#include <SimpleMath.h>

#include <array>
#include <cstdint>

namespace Input
{
	// 1P/2Pまでを想定する。
	// 入力履歴やコマンド判定側も、この上限を基準に配列を持てるようにする。
	constexpr int MaxPlayers = 2;

	// ゲーム全体で現在有効な入力マップ。
	// プレイヤーごとに別マップは持たず、UI中なら全員UI操作だけを見る。
	enum class InputActionMapId : uint8_t
	{
		Gameplay,
		UI,
		Count
	};

	// System側が参照する抽象アクション。
	// キーボードやゲームパッドの具体入力はInputBinding側でこの値へ丸め込む。
	enum class InputActionId : uint8_t
	{
		Move,
		Jump,
		AttackA,
		AttackB,
		AttackX,
		AttackY,
		Guard,
		Pause,
		Submit,
		Cancel,
		Throw,
		// トレーニング中の選手の状態と位置をリセットする。
		TrainingReset,
		Count
	};

	// 最後に入力されたデバイス種別を残し、操作説明UIの表示切り替えなどに使う。
	enum class InputDeviceType : uint8_t
	{
		None,
		Keyboard,
		Gamepad
	};

	// Actionが返す値の形。移動は Axis2D、攻撃やガードはButtonを想定する。
	// バトル中のジャンプは専用ボタンではなく、Move の 7 / 8 / 9 方向から作る。
	enum class InputValueType : uint8_t
	{
		Button,
		Axis1D,
		Axis2D
	};

	struct InputValue
	{
		// 入力有無の判定に使う値の形式。
		InputValueType type = InputValueType::Button;
		// ボタンの0/1、単軸の値、または2軸ベクトルの長さ。
		float scalar = 0.0f;
		// 2軸入力の方向と大きさ。ボタン・単軸ではXに値を入れる。
		DirectX::SimpleMath::Vector2 axis = DirectX::SimpleMath::Vector2::Zero;

		/// <summary>
		/// Button 入力を InputValue の 0/1 値に変換する。
		/// </summary>
		/// <param name="pressed">ボタンが押されているかどうか。</param>
		/// <returns>Button 型の InputValue。</returns>
		static InputValue Button(bool pressed);
		/// <summary>
		/// 1 軸入力を InputValue に変換する。
		/// </summary>
		/// <param name="value">1 軸の入力値。</param>
		/// <returns>Axis1D 型の InputValue。</returns>
		static InputValue Axis1D(float value);
		/// <summary>
		/// 2 軸入力を InputValue に変換する。
		/// </summary>
		/// <param name="value">2 軸の入力値。</param>
		/// <returns>Axis2D 型の InputValue。</returns>
		static InputValue Axis2D(const DirectX::SimpleMath::Vector2& value);

		/// <summary>
		/// 入力値がしきい値以上か判定する。
		/// </summary>
		/// <param name="threshold">入力中とみなすしきい値。</param>
		/// <returns>入力が有効なら true。</returns>
		bool IsActive(float threshold = 0.5f) const;
	};

	struct InputActionState
	{
		// 現在のフレームで合成したアクション値。
		InputValue value;
		// 前フレームの確定値。押下・解放の判定に使う。
		InputValue previousValue;

		// 前フレームは無効で、今フレームに入力が有効になった場合はtrue。
		bool trigger = false;
		// 今フレームの入力が有効ならtrue。
		bool press = false;
		// 前フレームの入力が有効で、今フレームに終了した場合はtrue。
		bool release = false;

		// この Action の今フレーム値を発生させたデバイス。
		// 入力が無いフレームは None に戻る。
		InputDeviceType deviceType = InputDeviceType::None;
	};

	using ActionStateArray = std::array<InputActionState, static_cast<size_t>(InputActionId::Count)>;

	struct PlayerInputState
	{
		// Player ごとの全 Action 状態。
		ActionStateArray actions = {};

		// 最後に有効入力を出したデバイス。入力が無いフレームでも保持する。
		InputDeviceType lastUsedDeviceType = InputDeviceType::None;

		// キーボード入力をこの Player に許可するか。既定では Player 0 のみ true。
		bool keyboardAssigned = false;

		// 代表ゲームパッド番号。実際の入力割り当ては InputBinding 側の gamepadIndex を優先する。
		int gamepadIndex = -1;
	};
}
