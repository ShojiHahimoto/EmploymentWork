#pragma once

#include <array>

class World;
enum class BattleResult;
namespace BattleSetup
{
	struct BattleSetupData;
}

/// <summary>リザルトの選択肢。数値が高いほど両者の決定が異なるときに優先する。</summary>
enum class BattleResultChoice
{
	// 全員の決定が揃うまで保持する未確定値。
	None = -1,
	// 同じ対戦設定で試合をやり直す。
	Rematch,
	// 対戦設定を引き継ぎ、キャラクター選択へ戻る。
	CharacterSelect,
	// タイトルへ戻る。選択が分かれたときの最優先。
	Title
};

/// <summary>各プレイヤーのフォーカスと決定状態を対戦シーン内に保持する。</summary>
struct BattleResultMenu
{
	struct Player
	{
		// 現在選んでいるリザルト項目の番号。
		int cursor = 0;
		// この対戦枠のプレイヤーが決定済みならtrue。
		bool confirmed = false;
		// 押下開始判定用の前回入力。順に上、下、決定、キャンセル。
		std::array<bool, 4> previous{};
	};

	// 対戦枠順のリザルト選択状態。
	std::array<Player, 2> players{};
	// リザルトメニューを表示・操作する状態ならtrue。
	bool active = false;
	// 前回更新でウィンドウが前面にあり、押下開始を比較できる状態ならtrue。
	bool inputPrimed = false;
	// 両者の決定を集約した遷移先。確定前はNone。
	BattleResultChoice choice = BattleResultChoice::None;
};

/// <summary>
/// ラウンド決着の理由
/// </summary>
enum class RoundEndReason
{
	// ラウンドの勝敗が未確定。
	None,
	// 片側のHPが尽きた。
	KnockOut,
	// 同じ判定フレームで両者のHPが尽きた。
	DoubleKnockOut,
	// タイマーが0に達し、残りHPで勝敗を判定した。
	TimeOver
};

/// <summary>60fpsの固定フレーム単位で指定するラウンド演出時間。</summary>
struct BattleRoundTiming
{
	// ラウンド開始からラウンド番号を表示するまでの時間。
	int roundIntroDelayFrames = 24;
	// ラウンド番号を表示する時間。
	int roundDisplayFrames = 60;
	// ラウンド番号の表示終了からFIGHTの表示までの時間。
	int roundToFightFrames = 10;
	// FIGHTを表示する時間。
	int fightDisplayFrames = 32;
	// FIGHTの表示終了から操作解禁までの時間。
	int fightToControlFrames = 4;
	// ラウンド決着から決着バナー表示までの時間。
	int roundEndDisplayDelayFrames = 5;
	// ラウンド決着バナーを表示する時間。
	int roundEndDisplayFrames = 56;
	// 決着バナー表示終了後の待機時間。
	int roundEndAfterDisplayFrames = 8;
	// 決着時の停止解除から勝利モーション開始までの時間。
	int releaseToVictoryFrames = 30;
	// ラウンド間で勝利モーションを見せる時間。
	int victoryMotionFrames = 115;
	// 試合結果を表示してから結果メニューへ進むまでの時間。
	int matchResultDisplayFrames = 85;
	// 相打ちKOで両者のダウンを見せる時間。
	int doubleKnockoutDownFrames = 60;
	// 暗転が完了するまでの時間。
	int fadeOutFrames = 20;
	// 暗転から画面を戻す時間。
	int fadeInFrames = 18;
};

struct BattleRoundState
{
	// 対戦枠順の取得ポイント。
	std::array<int, 2> points{};
	// 現在のラウンド番号。先頭は1。
	int number = 1;
	// ラウンド進行で使う残り待ちフレーム数。
	int waitFrames = 0;
	// 現在のラウンドの決着理由。進行中はNone。
	RoundEndReason endReason = RoundEndReason::None;
};

class BattleResultSystem
{
public:
	/// <summary>演出時間をJSONから読み、未指定や不正な値には既定時間を使う。</summary>
	/// <returns>固定フレーム単位の演出時間。</returns>
	static BattleRoundTiming LoadTiming();
	/// <summary>前ラウンドの決着理由を消し、新ラウンドの開始待ちを設定する。</summary>
	/// <param name="world">ラウンドタイマーを保持する World。</param>
	/// <param name="round">得点を保持したまま開始待ちに切り替えるラウンド状態。</param>
	/// <param name="introFrames">操作解禁までのフレーム数。0ならタイマーを即時に開始する。</param>
	static void BeginRound(World& world, BattleRoundState& round, int introFrames);
	/// <summary>ラウンドの待ち時間を1フレーム進め、開始待ちが終わったときだけタイマーを動かす。</summary>
	/// <param name="world">ラウンドタイマーを保持する World。</param>
	/// <param name="round">残り待ち時間と決着理由を保持するラウンド状態。</param>
	static void AdvanceWait(World& world, BattleRoundState& round);
	/// <summary>ラウンドの決着を判定し、内部得点を一度だけ更新する。</summary>
	/// <param name="world">BattlePlayerId、HealthComponent、BattleTimerComponent を保持する World。</param>
	/// <param name="round">取得ポイントと現在のラウンド状態。</param>
	/// <remarks>HUDへ得点を表示するタイミングは決着演出側が決める。</remarks>
	static void Update(World& world, BattleRoundState& round);
	/// <summary>両者の取得ポイントから、2ポイント先取制の試合結果を判定する。</summary>
	/// <param name="round">両者の取得ポイントを保持するラウンド状態。</param>
	/// <returns>試合結果。両者とも2ポイント未満なら None。</returns>
	static BattleResult GetMatchResult(const BattleRoundState& round);
	/// <summary>人間側の独立したUI入力を処理し、必要な決定が揃ったら優先度が高い選択を記録する。</summary>
	/// <param name="setup">対戦に使ったデバイスとCPUの割り当て。</param>
	/// <param name="menu">リザルトのカーソル、決定状態、遷移先。</param>
	static void UpdateMenu(const BattleSetup::BattleSetupData& setup, BattleResultMenu& menu);

private:
	/// <summary>
	/// HPが尽きた側を調べ、片側なら相手の勝利、両側なら引き分けを確定する。
	/// </summary>
	/// <param name="world">BattlePlayerId と HealthComponent を保持する World。</param>
	/// <returns>勝敗を確定した場合は true。</returns>
	static bool ResolveKnockOut(World& world);
	/// <summary>
	/// ラウンドタイマーを 1 フレーム進め、0 になったら残り HP で勝敗を確定する。
	/// </summary>
	/// <param name="world">BattleTimerComponent と HealthComponent を保持する World。</param>
	/// <returns>タイムアップで勝敗を確定した場合は true。</returns>
	static bool UpdateTimerAndResolveTimeUp(World& world);
};
