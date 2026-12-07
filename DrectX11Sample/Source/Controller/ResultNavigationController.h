#pragma once

#include "Core/World.h"

class ResultNavigationController
{
public:
	/// <summary>リザルト画面で扱う勝敗結果を保持する。</summary>
	/// <param name="result">対戦で確定した勝敗結果。</param>
	explicit ResultNavigationController(BattleResult result);
	/// <summary>
	/// リザルト画面用の UI 入力マップを有効にする。
	/// </summary>
	void Enter();
	/// <summary>
	/// 決定・キャンセルまたは画面ボタンの要求を受けてタイトルへの遷移を予約する。
	/// </summary>
	/// <param name="returnRequestedByView">表示側でボタンが押されたか。</param>
	void Update(bool returnRequestedByView);

private:
	// リザルト入場時のログに出す確定済みの勝敗結果。
	BattleResult result;

	/// <summary>
	/// いずれかのプレイヤーに割り当てられた決定・キャンセル入力を検出する。
	/// </summary>
	/// <returns>決定またはキャンセルが今フレーム押された場合はtrue。</returns>
	bool WasReturnTriggered() const;
	/// <summary>
	/// リザルト画面を閉じて TitleScene へ戻る遷移を予約する。
	/// </summary>
	void RequestTitleScene();
};
