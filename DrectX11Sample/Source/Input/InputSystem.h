#pragma once

#include "Input/InputBindings.h"

#include <array>
#include <vector>

namespace Input
{
	class InputSystem
	{
	public:
		/// <summary>
		/// 入力設定、既定 Binding、Player 割り当てを初期化する。
		/// </summary>
		static void Initialize();

		/// <summary>
		/// 1 フレーム分の入力を取得し、ActionState の Trigger / Press / Release を確定する。
		/// </summary>
		static void Update();

		/// <summary>
		/// InputSystem が保持する Binding と Player 入力状態を破棄する。
		/// </summary>
		static void Shutdown();

		/// <summary>
		/// ゲーム全体で有効な ActionMap を切り替える。
		/// </summary>
		/// <param name="actionMap">切り替え先の ActionMap。</param>
		static void SetActionMap(InputActionMapId actionMap);
		/// <summary>
		/// 現在有効な ActionMap を取得する。
		/// </summary>
		/// <returns>現在の ActionMap。</returns>
		static InputActionMapId GetActionMap();

		/// <summary>
		/// 指定 Player の指定 Action 状態を取得する。
		/// </summary>
		/// <param name="playerIndex">取得する Player 番号。</param>
		/// <param name="action">取得する Action ID。</param>
		/// <returns>ActionState。範囲外の場合は空の状態。</returns>
		static const InputActionState& GetActionState(int playerIndex, InputActionId action);

		/// <summary>
		/// 指定 Player の全 Action 入力状態を取得する。
		/// </summary>
		/// <param name="playerIndex">取得する Player 番号。</param>
		/// <returns>PlayerInputState。範囲外の場合は Player 0 の状態。</returns>
		static const PlayerInputState& GetPlayerInputState(int playerIndex);

		/// <summary>
		/// 指定 Player が最後に使用した入力デバイス種別を取得する。
		/// </summary>
		/// <param name="playerIndex">取得する Player 番号。</param>
		/// <returns>最後に有効入力を出したデバイス種別。</returns>
		static InputDeviceType GetLastUsedDeviceType(int playerIndex);

		/// <summary>
		/// InputSystem が使う Binding 一式を差し替える。
		/// </summary>
		/// <param name="newBindings">新しく使う Binding 配列。</param>
		static void SetBindings(const std::vector<InputBinding>& newBindings);
		/// <summary>
		/// 現在設定されている Binding 一覧を取得する。
		/// </summary>
		/// <returns>読み取り専用の Binding 配列。</returns>
		static const std::vector<InputBinding>& GetBindings();

		/// <summary>
		/// 入力しきい値などの InputSettings を差し替える。
		/// </summary>
		/// <param name="newSettings">新しく使う入力設定。</param>
		static void SetSettings(const InputSettings& newSettings);
		/// <summary>
		/// 現在の InputSettings を取得する。
		/// </summary>
		/// <returns>読み取り専用の入力設定。</returns>
		static const InputSettings& GetSettings();

		/// <summary>
		/// InputSystem が確認する XInput ゲームパッドの最大数を取得する。
		/// </summary>
		/// <returns>XInput のゲームパッド最大数。</returns>
		static int GetMaxGamepadCount();
		/// <summary>共通UIマップから指定した機器の値のみを集める。</summary>
		/// <param name="gamepadIndex">パッド番号。-1の場合はキーボード。</param>
		/// <returns>他の機器を合流していないUI入力値。</returns>
		static PlayerInputState ReadDeviceUIActions(int gamepadIndex, bool allowDuringGameplay = false);
		/// <summary>
		/// 指定ゲームパッドが現在接続されているか確認する。
		/// </summary>
		/// <param name="gamepadIndex">確認する XInput ゲームパッド番号。</param>
		/// <returns>接続されていれば true。</returns>
		static bool IsGamepadConnected(int gamepadIndex);
		/// <summary>
		/// Win32 API から指定キーボードキーの現在状態を取得する。
		/// </summary>
		/// <param name="key">確認するキーボードキー。</param>
		/// <returns>押されていれば true。</returns>
		static bool IsKeyboardKeyDown(KeyboardKey key);
		/// <summary>
		/// 指定ゲームパッドの指定ボタンが押されているか確認する。
		/// </summary>
		/// <param name="gamepadIndex">XInput のゲームパッド番号。</param>
		/// <param name="button">確認するボタン。</param>
		/// <returns>接続されていてボタンが押されていれば true。</returns>
		static bool IsGamepadButtonDown(int gamepadIndex, GamepadButton button);
		/// <summary>指定した機器の左スティックをデッドゾーン適用後の値で取得する。</summary>
		/// <param name="gamepadIndex">XInputの機器番号。</param>
		/// <returns>左スティック入力。未接続ならゼロ。</returns>
		static DirectX::SimpleMath::Vector2 GetLeftStick(int gamepadIndex);

	private:
		// 現在有効な ActionMap。プレイヤーごとには分けない。
		static InputActionMapId currentActionMap;

		// 入力判定の調整値。
		static InputSettings settings;

		// キーやゲームパッド入力を Action へ変換する設定。
		static std::vector<InputBinding> bindings;

		// Player ごとの現在/前フレーム入力状態。
		static std::array<PlayerInputState, MaxPlayers> players;

		// 不正な参照要求に返す空状態。
		static InputActionState emptyActionState;

		/// <summary>
		/// 今フレーム値を前フレーム値へ退避し、Trigger / Press / Release を初期化する。
		/// </summary>
		static void UpdatePreviousValues();

		/// <summary>
		/// Binding 適用前に、今フレームの入力値だけを初期化する。
		/// </summary>
		static void ClearCurrentValues();

		/// <summary>
		/// Binding に対応する実デバイス入力を読み、Player の ActionState に反映する。
		/// </summary>
		/// <param name="binding">適用する入力 Binding。</param>
		static void ApplyBinding(const InputBinding& binding);
		/// <summary>共有操作にも機器別操作にも同じ物理割り当てを使う。</summary>
		/// <param name="binding">読み取る物理入力の割り当て。</param>
		/// <returns>現在の入力値。</returns>
		static InputValue ReadBinding(const InputBinding& binding);

		/// <summary>
		/// XInput のゲームパッド接続状態と入力値を、今フレーム用にまとめて取得する。
		/// </summary>
		static void UpdateGamepadStates();

		/// <summary>
		/// 前フレーム値と今フレーム値を比較し、全 Action の Trigger / Press / Release を確定する。
		/// </summary>
		static void FinalizeActionStates();

		/// <summary>
		/// Player 番号が InputSystem の管理範囲内か確認する。
		/// </summary>
		/// <param name="playerIndex">確認する Player 番号。</param>
		/// <returns>範囲内なら true。</returns>
		static bool IsValidPlayerIndex(int playerIndex);
		/// <summary>
		/// XInput のゲームパッド番号が管理範囲内か確認する。
		/// </summary>
		/// <param name="gamepadIndex">確認するゲームパッド番号。</param>
		/// <returns>範囲内なら true。</returns>
		static bool IsValidGamepadIndex(int gamepadIndex);
		/// <summary>
		/// 指定ゲームパッド Binding から Axis2D 入力を取得する。
		/// </summary>
		/// <param name="binding">ゲームパッド番号と Axis 入力元を持つ Binding。</param>
		/// <returns>接続されていれば Axis2D、未接続なら Zero。</returns>
		static DirectX::SimpleMath::Vector2 GetGamepadAxis2D(const GamepadAxis2DBinding& binding);

		/// <summary>
		/// 複数 Binding が同じ Action に割り当てられている場合に、入力値を合成する。
		/// </summary>
		/// <param name="player">入力値を反映する PlayerInputState。</param>
		/// <param name="binding">値の反映先 Action を持つ Binding。</param>
		/// <param name="value">合成する入力値。</param>
		/// <param name="deviceType">この入力値を発生させたデバイス種別。</param>
		static void MergeActionValue(PlayerInputState& player, const InputBinding& binding, const InputValue& value, InputDeviceType deviceType);
	};
}
