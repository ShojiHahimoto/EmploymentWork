#pragma once

#include <SimpleMath.h>

#include <algorithm>
#include <string>
#include <vector>

enum class AttackCancelType
{
	Normal,
	Special,
	Jump,
	Unknown
};

enum class AttackKind
{
	Normal,
	Special,
	Unknown
};

enum class AttackCommandId
{
	None,
	Hadouken,
	Tatsumaki,
	Shoryuu,
	Yoga,
	ReverseYoga,
	FullRotate,
	Unknown
};

enum class AttackUsableState
{
	Ground,
	Air,
	Unknown
};

enum class AttackHeight
{
	High,
	Mid,
	Low,
	Unknown
};

enum class HitReactionType
{
	Normal,
	Down,
	Burst,
	HardBurst,
	Unknown
};

enum class AttackSlotType
{
	Normal,
	Special,
	Unknown
};

enum class AttackButtonId
{
	None,
	AttackA,
	AttackB,
	AttackX,
	AttackY,
	Unknown
};

/// <summary>
/// 技の発生フレーム番号、持続フレーム数、攻撃終了後の硬直フレーム数を保持する。
/// </summary>
struct AttackFrameData
{
	// 攻撃ボタンを押したフレームを 1F とした時、何フレーム目から攻撃判定が出るか。最速は 2F。
	int startup = 2;
	// 攻撃判定が出続けるフレーム数。
	int active = 0;
	// 攻撃判定が消えた後、操作不能として残るフレーム数。
	int recovery = 0;
};

/// <summary>
/// AttackFrameData::startup を、0 始まりの actionFrame 上の攻撃判定開始フレームへ変換する。
/// </summary>
/// <param name="frame">変換する技フレーム情報。</param>
/// <returns>内部 actionFrame 上の active 開始フレーム。</returns>
inline int GetAttackActiveStartFrame(const AttackFrameData& frame)
{
	return std::max(2, frame.startup) - 1;
}

/// <summary>
/// AttackFrameData::active を負数にならない持続フレーム数として取得する。
/// </summary>
/// <param name="frame">確認する技フレーム情報。</param>
/// <returns>0 以上の active フレーム数。</returns>
inline int GetAttackActiveFrameCount(const AttackFrameData& frame)
{
	return std::max(0, frame.active);
}

/// <summary>
/// 攻撃判定が終了する内部 actionFrame を、終端を含まない形で取得する。
/// </summary>
/// <param name="frame">確認する技フレーム情報。</param>
/// <returns>active 終了直後の actionFrame。</returns>
inline int GetAttackActiveEndFrameExclusive(const AttackFrameData& frame)
{
	return GetAttackActiveStartFrame(frame) + GetAttackActiveFrameCount(frame);
}

/// <summary>
/// 技全体の操作不能フレーム数を取得する。
/// </summary>
/// <param name="frame">確認する技フレーム情報。</param>
/// <returns>active 開始前、active、recovery を合計した最低 1F の総フレーム数。</returns>
inline int GetAttackTotalFrames(const AttackFrameData& frame)
{
	return std::max(1, GetAttackActiveEndFrameExclusive(frame) + std::max(0, frame.recovery));
}

/// <summary>
/// 攻撃判定の発生 1F 目でヒットした時、攻撃側に残っている操作不能フレーム数を取得する。
/// </summary>
/// <param name="frame">確認する技フレーム情報。</param>
/// <returns>ヒットフレームの次フレーム以降、攻撃側が操作可能になるまでの残りフレーム数。</returns>
inline int GetAttackerRemainingFramesOnFirstActiveHit(const AttackFrameData& frame)
{
	const int firstActiveFrame = GetAttackActiveStartFrame(frame);
	return std::max(0, GetAttackTotalFrames(frame) - firstActiveFrame - 1);
}

/// <summary>
/// 保存済みスタンフレーム数を、発生 1F 目ヒット前提の硬直差へ変換する。
/// </summary>
/// <param name="frame">確認する技フレーム情報。</param>
/// <param name="stunFrames">保存済みのヒット/ガード硬直フレーム数。</param>
/// <returns>攻撃側が動ける時点で防御側に残る硬直差。正なら攻撃側有利。</returns>
inline int ConvertStunFramesToFrameAdvantage(const AttackFrameData& frame, int stunFrames)
{
	return std::max(0, stunFrames) - GetAttackerRemainingFramesOnFirstActiveHit(frame);
}

/// <summary>
/// 発生 1F 目ヒット前提の硬直差を、実行時に使うスタンフレーム数へ変換する。
/// </summary>
/// <param name="frame">確認する技フレーム情報。</param>
/// <param name="frameAdvantage">攻撃側が動ける時点で防御側に残したい硬直差。</param>
/// <returns>0 以上に丸めたヒット/ガード硬直フレーム数。</returns>
inline int ConvertFrameAdvantageToStunFrames(const AttackFrameData& frame, int frameAdvantage)
{
	return std::max(0, GetAttackerRemainingFramesOnFirstActiveHit(frame) + frameAdvantage);
}

/// <summary>
/// 指定 actionFrame が攻撃判定の active 範囲内か確認する。
/// </summary>
/// <param name="frame">確認する技フレーム情報。</param>
/// <param name="actionFrame">攻撃ボタンを押したフレームを 0 とする内部経過フレーム。</param>
/// <returns>active 中なら true。</returns>
inline bool IsAttackFrameActive(const AttackFrameData& frame, int actionFrame)
{
	return GetAttackActiveFrameCount(frame) > 0
		&& actionFrame >= GetAttackActiveStartFrame(frame)
		&& actionFrame < GetAttackActiveEndFrameExclusive(frame);
}

/// <summary>
/// 特定フレーム範囲で許可されるキャンセル設定を保持する。
/// </summary>
struct AttackCancelSettingData
{
	// キャンセルを許可する区間の開始フレーム。
	int startFrame = 0;
	// キャンセルを許可する区間の終了フレーム。
	int endFrame = 0;
	// 区間内で許可する遷移先の分類。
	std::vector<AttackCancelType> cancelTypes;
};

/// <summary>
/// 技が生成する 2D 当たり判定の形状を保持する。
/// 発生タイミングは AttackData::frame から GetAttackActiveStartFrame / IsAttackFrameActive で決定する。
/// </summary>
struct AttackHitboxData
{
	// 技を出したオブジェクトを基準とした矩形中心。Xは前方向を正とする。
	DirectX::SimpleMath::Vector2 offset = DirectX::SimpleMath::Vector2::Zero;
	// 矩形の全幅と全高。両方が正のとき接触判定に使う。
	DirectX::SimpleMath::Vector2 size = DirectX::SimpleMath::Vector2::Zero;
};

/// <summary>
/// 攻撃開始位置から見た、技性能としての実移動オフセットを保持する。
/// </summary>
struct AttackMovementKeyData
{
	// 攻撃開始フレームを 0 とする内部 actionFrame。
	int frame = 0;
	// 前方向を +X、上方向を +Y として保存する攻撃開始位置からの相対移動量。
	DirectX::SimpleMath::Vector2 offset = DirectX::SimpleMath::Vector2::Zero;
};

/// <summary>
/// assets/AttackData 配下の JSON 1 つに対応する技データ。
/// </summary>
struct AttackData
{
	// 保存ファイル名と対応する技 ID。
	std::string attackDataId;
	// 調整画面やデバッグ表示で使う表示名。
	std::string displayName;
	// ヒット時に相手 HP から減算する攻撃力。
	int damage = 0;

	// この攻撃がヒットした相手を Hitstun に固定する実行時フレーム数。Customize UI では硬直差から換算する。
	int hitstunFrames = 0;
	// この攻撃がガードされた相手を立ち/しゃがみガード硬直に固定する実行時フレーム数。Customize UI では硬直差から換算する。
	int guardstunFrames = 0;
	// 通常攻撃か必殺技か。入力候補の作成と編集画面で使う。
	AttackKind attackKind = AttackKind::Normal;
	// 必殺技用のコマンド種別。通常攻撃では None を使う。
	AttackCommandId commandId = AttackCommandId::None;
	// Ground / Air のどちらで発動できるか。
	AttackUsableState usableState = AttackUsableState::Ground;
	// 上段 / 中段 / 下段の攻撃属性。未記載 JSON は High として扱う。
	AttackHeight attackHeight = AttackHeight::High;
	// ヒット時にどの被弾反応を起こすか。細かい距離や速度は HitReactionSystem 側の共通設定で扱う。
	HitReactionType hitReactionType = HitReactionType::Normal;
	// 技に対応するモーションID。空文字の場合は技専用モーションなし。
	std::string motionDataId;
	// ヒット時に鳴らす SoundManager の音源 ID。空なら技種別に応じた既定SEを使う。
	std::string hitSoundId;
	// 発生・持続・硬直を管理する技フレーム設定。
	AttackFrameData frame;
	// trueならキャンセル設定を対戦中に適用し、falseなら編集値としてだけ保持する。
	bool canAttackCancel = false;
	// キャンセルを許可する区間と遷移先。
	AttackCancelSettingData cancelSetting;
	// 持続区間中に相手の被弾判定と比較する攻撃矩形。
	std::vector<AttackHitboxData> hitboxes;
	// 技中に Transform を実際に動かす移動キー。姿勢用 MotionData とは分けて管理する。
	std::vector<AttackMovementKeyData> movementKeys;
};

/// <summary>
/// キャラクターの技スロットと、参照する AttackData ID の対応だけを保持する。
/// </summary>
struct CharacterAttackSlotData
{
	// キャラクター内で割り当て先を識別するスロットID。
	std::string slotId;
	// 参照する技データの保存ID。
	std::string attackDataId;
	// 通常攻撃枠か必殺技枠かを示す区分。
	AttackSlotType slotType = AttackSlotType::Normal;
	// この技候補の登録に使う攻撃ボタン。
	AttackButtonId button = AttackButtonId::None;
	// groundAttackSlots / airAttackSlots など、スロット側が要求する発動可能状態。
	AttackUsableState slotUsableState = AttackUsableState::Ground;
};

/// <summary>
/// 対戦中に参照しやすいよう、slotId と読み込み済み AttackData をまとめたデータ。
/// </summary>
struct CharacterAssignedAttackData
{
	// 対戦中の攻撃候補や実行情報が参照するスロットID。
	std::string slotId;
	// 読み込み元の割り当て枠の分類。
	AttackSlotType slotType = AttackSlotType::Normal;
	// 技の入力を照合する攻撃ボタン。
	AttackButtonId button = AttackButtonId::None;
	// キャラクター側スロットが要求した地上/空中種別。読み込み検証後もデバッグ確認用に保持する。
	AttackUsableState slotUsableState = AttackUsableState::Ground;
	// スロットに割り当てられた読み込み済みの技データ。
	AttackData attack;
};
