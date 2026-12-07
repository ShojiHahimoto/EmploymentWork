#pragma once

#include "Scene/Scene.h"
#include "Core/World.h"

class ResultPresentationController
{
public:
	/// <summary>表示する対戦結果と初期画面サイズを保持する。</summary>
	/// <param name="result">表示する勝敗結果。</param>
	/// <param name="initialWidth">初期の画面幅。単位はピクセル。</param>
	/// <param name="initialHeight">初期の画面高さ。単位はピクセル。</param>
	ResultPresentationController(BattleResult result, int initialWidth, int initialHeight);

	/// <summary>
	/// 結果表示を描画し、タイトルへ戻るボタンの操作を記録する。
	/// </summary>
	void Draw();
	/// <summary>画面サイズを結果ウィンドウの配置に反映する。</summary>
	/// <param name="width">新しい画面幅。単位はピクセル。</param>
	/// <param name="height">新しい画面高さ。単位はピクセル。</param>
	void OnResize(int width, int height);
	/// <summary>
	/// 描画時に記録したタイトル復帰操作を一度だけ取得する。
	/// </summary>
	/// <returns>タイトル復帰が要求されていた場合は true。</returns>
	bool ConsumeReturnRequest();

private:
	// ウィンドウに表示する確定済みの対戦結果。
	BattleResult result;
	// 描画時に受け付け、更新側がまだ消費していないタイトル復帰要求。
	bool returnRequested = false;
	// 結果ウィンドウを中央に配置するための画面幅。単位はピクセル。
	int width = 0;
	// 結果ウィンドウを中央に配置するための画面高さ。単位はピクセル。
	int height = 0;
};
