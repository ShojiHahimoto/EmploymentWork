#pragma once

#include "Data/AttackData.h"

/// <summary>全キャラクターで共有する投げの設定。</summary>
struct ThrowData
{
	/// <summary>共通投げ設定の保存・読込に使うID。</summary>
	static constexpr char CommonId[] = "Throw/Common";
	/// <summary>始動から空振り硬直までの既定モーションID。</summary>
	static constexpr char CommonMotionId[] = "Attack/Throw/Common";
	/// <summary>成立後に投げ側が再生する標準モーションID。</summary>
	static constexpr char AttackerMotionId[] = "Common/ThrowExecute";
	/// <summary>成立後に被投げ側が再生する標準モーションID。</summary>
	static constexpr char DefenderMotionId[] = "Common/ThrownExecute";
	/// <summary>掴み補正と二体プレビューで使う基準間隔。</summary>
	static constexpr float GrabGap = 4.0f;

	/// <summary>エディターに表示する共通投げの名前。</summary>
	std::string displayName;
	/// <summary>始動から空振り硬直までに再生するモーションID。</summary>
	std::string motionDataId = CommonMotionId;
	/// <summary>投げ成立後に相手から減らすHP。接触や抜けでは適用しない。</summary>
	int damage = 1000;
	/// <summary>成立後にHPを減らす0始まりのフレーム。-1は両役が拘束される最終フレーム。</summary>
	int damageFrame = -1;
	/// <summary>接触後に被投げ側の抜け入力を受け付けるフレーム数。</summary>
	int throwTechFrames = 8;
	/// <summary>始動の発生・持続・空振り硬直の設定。</summary>
	AttackFrameData frame;
	/// <summary>持続フレーム中に使う投げ判定の位置とサイズ。</summary>
	std::vector<AttackHitboxData> hitboxes;
	/// <summary>投げ始動時の位置を基準にした実移動のキー。</summary>
	std::vector<AttackMovementKeyData> movementKeys;
	/// <summary>成立後の投げ側の実移動キー。</summary>
	std::vector<AttackMovementKeyData> attackerMovement;
	/// <summary>成立後の被投げ側の実移動キー。</summary>
	std::vector<AttackMovementKeyData> defenderMovement;
	/// <summary>成立後の実移動キーを保存済みならtrue。旧オフセット移行の判定に使う。</summary>
	bool hasExecutionMovement = false;
};

bool LoadCommonThrowData(ThrowData& data);
bool SaveCommonThrowData(const ThrowData& data);

/// <summary>成立後の二体モーションと移動を保存する投げスロット。</summary>
struct ThrowSlotData
{
	/// <summary>スロット一覧に出す名前。</summary>
	std::string displayName;
	/// <summary>成立中にHPを減らす0始まりのフレーム。</summary>
	int damageFrame = -1;
	/// <summary>投げ側の実移動キー。</summary>
	std::vector<AttackMovementKeyData> attackerMovement;
	/// <summary>被投げ側の実移動キー。</summary>
	std::vector<AttackMovementKeyData> defenderMovement;
};

inline constexpr int ThrowSlotCount = 5;
std::string BuildThrowSlotId(bool back, int index);
std::string BuildThrowMotionId(const std::string& slotId, bool defender);
bool LoadThrowSlot(const std::string& slotId, ThrowSlotData& data);
bool SaveThrowSlot(const std::string& slotId, const ThrowSlotData& data);
