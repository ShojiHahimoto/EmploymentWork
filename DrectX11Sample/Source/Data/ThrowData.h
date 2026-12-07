#pragma once

#include "Data/AttackData.h"

/// <summary>全キャラクターで共有する投げの設定。</summary>
struct ThrowData
{
	// 共通投げ設定の保存・読込に使うID。
	static constexpr char CommonId[] = "Throw/Common";
	// 始動から空振り硬直までの既定モーションID。
	static constexpr char CommonMotionId[] = "Attack/Throw/Common";
	// 成立後に投げ側が再生する標準モーションID。
	static constexpr char AttackerMotionId[] = "Common/ThrowExecute";
	// 成立後に被投げ側が再生する標準モーションID。
	static constexpr char DefenderMotionId[] = "Common/ThrownExecute";
	// 掴み補正と二体プレビューで使う基準間隔。
	static constexpr float GrabGap = 4.0f;

	// エディターに表示する共通投げの名前。
	std::string displayName;
	// 始動から空振り硬直までに再生するモーションID。
	std::string motionDataId = CommonMotionId;
	// 投げ成立後に相手から減らすHP。接触や抜けでは適用しない。
	int damage = 1000;
	// 成立後にHPを減らす0始まりのフレーム。-1は両役が拘束される最終フレーム。
	int damageFrame = -1;
	// 接触後に被投げ側の抜け入力を受け付けるフレーム数。
	int throwTechFrames = 8;
	// 始動の発生・持続・空振り硬直の設定。
	AttackFrameData frame;
	// 持続フレーム中に使う投げ判定の位置とサイズ。
	std::vector<AttackHitboxData> hitboxes;
	// 投げ始動時の位置を基準にした実移動のキー。
	std::vector<AttackMovementKeyData> movementKeys;
	// 成立後の投げ側の実移動キー。
	std::vector<AttackMovementKeyData> attackerMovement;
	// 成立後の被投げ側の実移動キー。
	std::vector<AttackMovementKeyData> defenderMovement;
	// 成立後の実移動キーを保存済みならtrue。旧オフセット移行の判定に使う。
	bool hasExecutionMovement = false;
};

/// <summary>既存の共通投げJSONから投げ専用の設定を読み込む。</summary>
/// <param name="data">読み込んだ設定の出力先。</param>
/// <returns>読み込みに成功した場合はtrue。</returns>
bool LoadCommonThrowData(ThrowData& data);
/// <summary>共通投げ設定を投げ専用のJSONとして保存する。</summary>
/// <param name="data">始動、投げ抜け受付、ダメージを含む共通設定。</param>
/// <returns>ファイルの書き込みに成功した場合はtrue。</returns>
bool SaveCommonThrowData(const ThrowData& data);

/// <summary>成立後の二体モーションと移動を保存する投げスロット。</summary>
struct ThrowSlotData
{
	// スロット一覧に出す名前。
	std::string displayName;
	// 成立中にHPを減らす0始まりのフレーム。-1なら両役が拘束される最終フレーム。
	int damageFrame = -1;
	// 投げ側の実移動キー。
	std::vector<AttackMovementKeyData> attackerMovement;
	// 被投げ側の実移動キー。
	std::vector<AttackMovementKeyData> defenderMovement;
};

inline constexpr int ThrowSlotCount = 5;
/// <summary>前後の分類と0始まりの番号から投げスロットIDを作る。</summary>
/// <param name="back">後ろ投げならtrue。</param>
/// <param name="index">0始まりの枠番号。</param>
/// <returns>投げの保存先ID。</returns>
std::string BuildThrowSlotId(bool back, int index);
/// <summary>投げ枠と役に対応するモーションIDを作る。</summary>
/// <param name="slotId">投げの保存先ID。</param>
/// <param name="defender">被投げ側ならtrue。</param>
/// <returns>役別のモーションID。</returns>
std::string BuildThrowMotionId(const std::string& slotId, bool defender);
/// <summary>成立後の役別移動と表示名を読み込む。</summary>
/// <param name="slotId">投げの保存先ID。</param>
/// <param name="data">読み込んだ設定の格納先。</param>
/// <returns>名前のある保存済み設定、または前投げ先頭枠の旧データを読み込めた場合はtrue。</returns>
bool LoadThrowSlot(const std::string& slotId, ThrowSlotData& data);
/// <summary>成立した投げの設定をスロット別に保存する。</summary>
/// <param name="slotId">保存先を指定する投げスロットID。</param>
/// <param name="data">名前、ダメージフレーム、両役の移動を持つ成立データ。</param>
/// <returns>ファイルの書き込みに成功した場合はtrue。</returns>
bool SaveThrowSlot(const std::string& slotId, const ThrowSlotData& data);
