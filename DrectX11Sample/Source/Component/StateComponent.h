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
	VerticalJumpStartup,		//垂直ジャンプ以降中
	FrontJumpStartup,			//前ジャンプ中
	BackJumpStartup,			//後ろジャンプ中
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
	ThrowLocked,                // 投げ抜け受付中または抜け演出中。
	ThrowStartup,               // 投げの発生・持続・空振り硬直。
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
	/// <summary>投げ始動時に選んだ成立スロットID。</summary>
	std::string throwSlotId;
	// StateUpdateSystem が確定した、今フレームの最終行動。
	PlayerActionState currentActionState = PlayerActionState::Idle;

	// プレイヤーの対面方向。
	FacingDirection facingDirection = FacingDirection::Right;

	// 現在の ActionState に入った瞬間の対面方向。
	// ジャンプなど、途中で向きが変わると困る行動の基準方向として使う。
	FacingDirection actionStartFacingDirection = FacingDirection::Right;

	// バトルカメラの Y 追従対象かどうか。
	// 通常ジャンプ由来の空中移動は追い、バーストなどの被弾吹き飛びは追わない。
	CameraYFollowMode cameraYFollowMode = CameraYFollowMode::None;

	// Down 状態の再生モーション種別。
	// ゲームロジック上は同じ Down のまま、空中被弾着地などの見た目だけを切り替える。
	DownMotionType downMotionType = DownMotionType::Default;

	// currentActionState に入ってからの経過フレーム。
	// StateUpdateSystem が State 遷移と合わせて更新する。
	int actionFrame = 0;

	// 現在の ActionState を何フレーム維持するか。
	// 攻撃開始時は StateUpdateSystem が AttackData から計算して保存する。
	int actionDurationFrames = 0;

	// 接地、被弾、キャンセルなどの判定材料。
	// 今後 GroundSystem / HitResolveSystem / AttackSystem が更新する想定。
	bool isGrounded = true;
	/// <summary>床接触に使う、今フレームの姿勢の最低Y。モデル原点からの相対値。</summary>
	float poseFloorOffsetY = 0.0f;
	/// <summary>技の開始基準に対して、実移動キーが地上より上を指定している場合はtrue。</summary>
	bool attackMovementAboveGround = false;
	/// <summary>空中技の速度積分を含む、床補正を含まない移動キーの基準Y。</summary>
	float attackMovementBaseY = 0.0f;
	/// <summary>縦の移動キーが現在の技の座標を制御している場合はtrue。</summary>
	bool hasAttackMovementBase = false;
	/// <summary>今フレームの縦キー。空中技の着地時に基準Yを再設定するために使う。</summary>
	float attackMovementOffsetY = 0.0f;
	/// <summary>実座標を動かさず、接地する姿勢の描画だけを上下に補正する量。</summary>
	float visualFloorOffsetY = 0.0f;
	/// <summary>待機の基準姿勢からラウンド開始時に一度だけ求める描画補正。</summary>
	float neutralFloorOffsetY = 0.0f;
	/// <summary>地上攻撃の縦移動を始める前の対戦上のY座標。</summary>
	float groundAttackOriginY = 0.0f;
	/// <summary>地上攻撃終了時に復帰させる基準Yを保持している場合はtrue。</summary>
	bool hasGroundAttackOrigin = false;
	// 今フレーム攻撃を受けない状態なら true。
	// ダウン/起き上がりなどの状態由来と、今後追加する技フレーム由来の無敵をここに集約する。
	bool isInvincible = false;
	bool hitstunRequested = false;
	// 現在の Hitstun を何フレーム維持するか。HitResolveSystem が AttackData から設定する。
	int hitstunDurationFrames = 30;
	// 現在の立ち/しゃがみガード硬直を何フレーム維持するか。HitResolveSystem が AttackData から設定する。
	int guardstunDurationFrames = 30;
};
