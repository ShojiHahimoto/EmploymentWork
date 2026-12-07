#pragma once

#include "UI/UIRoot.h"
#include "UI/UIRenderer.h"

enum class TitleMenuCommand
{
	None,
	StartTrainingSetup,
	StartBattleSetup,
	OpenCustomize
};

class TitleMenuController
{
public:
	/// <summary>タイトル用の画面サイズを保持する。</summary>
	/// <param name="initialWidth">画面幅。</param>
	/// <param name="initialHeight">画面高さ。</param>
	TitleMenuController(int initialWidth, int initialHeight);
	/// <summary>入場時の初期選択と入力捕捉を初期化する。</summary>
	void Enter();
	/// <summary>共通UIと入力アクションの状態からメニュー操作を更新する。</summary>
	void Update();
	/// <summary>指定された入力で選択を更新し、確定された操作を保持する。</summary>
	/// <param name="input">共通UI入力。</param>
	/// <param name="horizontal">UI左右軸。</param>
	/// <param name="submitDown">決定の押下状態。</param>
	void UpdateInput(const GameUI::InputFrame& input, float horizontal, bool submitDown);
	/// <summary>保持しているロゴとメニューボタンを描画する。</summary>
	/// <param name="renderer">共通レンダラー。</param>
	void Draw(Renderer& renderer);
	/// <summary>新しい画面サイズをメニュー配置へ反映する。</summary>
	/// <param name="width">画面幅。単位はピクセル。</param>
	/// <param name="height">画面高さ。単位はピクセル。</param>
	void OnResize(int width, int height);
	/// <summary>遷移要求を一度だけ取り出す。</summary>
	/// <returns>保留している要求。</returns>
	TitleMenuCommand ConsumeCommand();

private:
	/// <summary>透明余白を除いた、選択状態によらず固定の操作矩形を返す。</summary>
	/// <param name="index">左から0始まりの項目番号。</param>
	/// <returns>入力範囲。</returns>
	GameUI::Rect GetButtonBounds(int index) const;
	/// <summary>既存のボタン画像を基準画面上で等間隔に中央配置する。</summary>
	/// <param name="index">左から0始まりの項目番号。</param>
	/// <returns>透明余白を含む画像の基準矩形。</returns>
	GameUI::Rect GetButtonImageRect(int index) const;
	/// <summary>基準画面を縦横比固定でクライアント領域に収める。</summary>
	/// <param name="reference">1672x941基準の矩形。</param>
	/// <returns>画面上の矩形。</returns>
	GameUI::Rect MapRect(const GameUI::Rect& reference) const;
	/// <summary>タイトル画像と文字を共通レンダラーの描画要求へ変換する。</summary>
	void BuildDrawCommands();
	// マウスの押下捕捉を担当する共通UI。
	GameUI::Root inputRoot;
	// 現在の配置と選択から生成した描画要求。
	std::vector<GameUI::DrawCommand> drawCommands;
	// マウスとパッドが共有する現在の選択番号。
	int selectedIndex = 1;
	// 前回の横入力方向。左は-1、中立は0、右は1。
	int previousDirection = 0;
	// 決定ボタンが一度離され、押し直しを受け付けられる場合はtrue。
	bool submitArmed = false;
	// 決定の押下開始を判定するために保持する前回の押下状態。
	bool previousSubmitDown = false;
	// ポインタが一度離され、新規クリックを捕捉できる場合はtrue。
	bool pointerArmed = false;
	// 遷移担当がまだ消費していない確定操作。
	TitleMenuCommand pendingCommand = TitleMenuCommand::None;
	// メニューを配置する画面の幅。単位はピクセル。
	int width = 0;
	// メニューを配置する画面の高さ。単位はピクセル。
	int height = 0;
};
