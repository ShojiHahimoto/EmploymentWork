#pragma once

#include "Controller/TitleMenuController.h"

class TitleNavigationController
{
public:
	/// <summary>
	/// タイトル画面で使う UI 入力マップを有効にする。
	/// </summary>
	void Enter();
	/// <summary>
	/// メニューで確定した選択と開発用ショートカットから遷移先を決める。
	/// </summary>
	/// <param name="menuCommand">メニュー更新側が確定した操作。</param>
	void Update(TitleMenuCommand menuCommand);

private:
	// Pキーの押下開始を検出するために保持する前フレームの状態。
	bool customizeKeyPressedLastFrame = false;
	// Bキーの押下開始を検出するために保持する前フレームの状態。
	bool battleShortcutKeyPressedLastFrame = false;

	/// <summary>
	/// 技調整画面へ入る P キーの押下開始を検出する。
	/// </summary>
	/// <returns>P キーが今フレーム押された場合は true。</returns>
	bool WasCustomizeTriggered();
	/// <summary>
	/// セットアップを飛ばす開発用 B キーの押下開始を検出する。
	/// </summary>
	/// <returns>B キーが今フレーム押された場合は true。</returns>
	bool WasBattleShortcutTriggered();
	/// <summary>
	/// トレーニングと通常対戦で共有するセットアップへの切り替えを予約する。
	/// </summary>
	/// <param name="isBattle">通常対戦を選んだ場合はtrue。</param>
	void RequestBattleSetupScene(bool isBattle);
	/// <summary>
	/// タイトルからカスタマイズ選択シーンへの切り替えを予約する。
	/// </summary>
	void RequestCustomizeScene();
	/// <summary>
	/// デバッグ用にセットアップなしでトレーニングを開始する。
	/// </summary>
	void RequestTrainingScene();
};
