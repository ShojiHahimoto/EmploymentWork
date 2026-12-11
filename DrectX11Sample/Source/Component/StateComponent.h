#pragma once

#include "Component/Component.h"
#include <string>

enum class PlayerActionState
{
	Idle,						//待機
	Crouch,						//しゃがみ
	StandGuard,					//立ちガード姿勢
	CrouchGuard,				//しゃがみガード姿勢
	FrontWalk,					//前歩き
	BackWalk,					//後ろ歩き
	// 垂直ジャンプで離陸するまでの準備状態。
	VerticalJumpStartup,
	// 前ジャンプで離陸するまでの準備状態。
	FrontJumpStartup,
	// 後ろジャンプで離陸するまでの準備状態。
	BackJumpStartup,
	VerticalJump,				//垂直ジャンプ
	FrontJump,					//前ジャンプ
	BackJump,					//後ろジャンプ
	Fall,						//落下
	GroundAttack,				//地上攻撃
	AirAttack,					//空中攻撃
	LandingRecovery,			//着地硬直
	Hitstun,					//ヒット硬直
	StandGuardstun,				//立ちガード硬直
	CrouchGuardstun,			//しゃがみガード硬直
	AirHitstun,					//空中ヒット硬直
	Down,						//ダウン
	// 掴み後の投げ抜け受付・成立演出・投げ抜け演出による拘束状態。
	ThrowLocked,
	// 通常の投げ判定を出す動作。接触しなければ空振り硬直まで含む。
	ThrowStartup,
	WakeUp,						//起き上がり
};

// 対面方向
enum class FacingDirection
{
	Right,
	Left
};

// バトルカメラが Player の Y 方向移動を追従してよいかを表す。
enum class CameraYFollowMode
{
	None,
	NaturalJump,
	Ignore
};

// Down 状態へ入った経路に応じて、見た目用のダウンモーションを選ぶ。
enum class DownMotionType
{
	Default,
	AirToDown,
	/// <summary>投げで倒れた後にAirToDownの終端姿勢を保持する。</summary>
	ThrowLanding
};

struct StateComponent : public Component
{
	// 投げ始動時に選んだ成立スロットID。
	std::string throwSlotId;
	// 今フレームに各システムが参照する確定行動。
	PlayerActionState currentActionState = PlayerActionState::Idle;

	// 論理上の対面方向。左右の相対入力や描画方向の基準。
	FacingDirection facingDirection = FacingDirection::Right;

	// 行動開始時の対面方向。途中の振り向きに影響されない移動の基準。
	FacingDirection actionStartFacingDirection = FacingDirection::Right;

	// 通常ジャンプなどの上下移動をカメラ追従に含めるかを示す区分。
	CameraYFollowMode cameraYFollowMode = CameraYFollowMode::None;

	// 同じダウン状態でも、倒れた経路に応じて姿勢と継続時間を選ぶ区分。
	DownMotionType downMotionType = DownMotionType::Default;

	// 現在の行動に入ってからの経過フレーム。
	int actionFrame = 0;

	// 被弾硬直を設定し直すたびに進む更新番号。
	unsigned int hitstunRevision = 0;

	// 現在の行動の遷移判定に使う継続フレーム数。
	int actionDurationFrames = 0;

	// 対戦ロジック上の接地状態。trueなら地上扱い。
	bool isGrounded = true;
	// 床接触に使う、今フレームの姿勢の最低Y。モデル原点からの相対値。
	float poseFloorOffsetY = 0.0f;
	// 技の開始基準に対して、実移動キーが地上より上を指定している場合はtrue。
	bool attackMovementAboveGround = false;
	// 空中技の速度積分を含む、床補正を含まない移動キーの基準Y。
	float attackMovementBaseY = 0.0f;
	// 縦の移動キーが現在の技の座標を制御している場合はtrue。
	bool hasAttackMovementBase = false;
	// 今フレームの縦キー。空中技の着地時に基準Yを再設定するために使う。
	float attackMovementOffsetY = 0.0f;
	// 実座標を動かさず、接地する姿勢の描画だけを上下に補正する量。
	float visualFloorOffsetY = 0.0f;
	// 待機の基準姿勢からラウンド開始時に一度だけ求める描画補正。
	float neutralFloorOffsetY = 0.0f;
	// 地上攻撃の縦移動を始める前の対戦上のY座標。
	float groundAttackOriginY = 0.0f;
	// 地上攻撃終了時に復帰させる基準Yを保持している場合はtrue。
	bool hasGroundAttackOrigin = false;
	// 今フレームの攻撃接触を無効にする無敵状態ならtrue。
	bool isInvincible = false;
	// 被弾によるのけぞりへの遷移要求がある場合はtrue。
	bool hitstunRequested = false;
	// 被弾結果から設定されるのけぞりの継続フレーム数。
	int hitstunDurationFrames = 30;
	// ガード結果から設定される立ち・しゃがみガード硬直の継続フレーム数。
	int guardstunDurationFrames = 30;
};
