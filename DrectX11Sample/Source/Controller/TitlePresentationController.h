#pragma once

#include "Core/Renderer.h"
#include "Core/World.h"
#include "Data/AttackData.h"
#include <string>
#include <vector>

struct CharacterData;

struct PreparedTitlePresentation
{
	// 展示が次の攻撃を始めるまでの待機フレーム数。
	int waitFrames = 300;
	// 読み込みに成功した技を、演出で試す順に保持する。
	std::vector<AttackData> attacks;
};

/// <summary>中央固定モデルの周回カメラと、待機・攻撃の順次演出を管理する。</summary>
class TitlePresentationController
{
  public:
	/// <summary>待機秒数と攻撃データを、GPUや現在のシーンに触れずに読み込む。</summary>
	/// <returns>タイトル演出の設定。不正な設定や技は読み飛ばす。</returns>
	static PreparedTitlePresentation Prepare();
	/// <summary>展示モデルと設定を初期化し、待機モーションの再生を開始する。</summary>
	/// <param name="world">展示用World。</param>
	/// <param name="prepared">ワーカーが準備した演出設定。</param>
	/// <param name="character">展示キャラクターの準備済みデータ。</param>
	void Enter(World &world, const PreparedTitlePresentation &prepared, std::shared_ptr<const CharacterData> character);

	/// <summary>展示カメラとキャラクターのモーション再生を進める。</summary>
	/// <param name="world">展示用World。</param>
	/// <remarks>固定60fpsの展示更新。キャラクターの位置は展示位置に固定する。</remarks>
	void Update(World &world);

	/// <summary>見た目オフセットを反映したモデルと、その影が落ちる部屋を描画する。</summary>
	/// <param name="world">展示用World。</param>
	/// <param name="renderer">描画先。</param>
	/// <param name="width">画面幅。</param>
	/// <param name="height">画面高さ。</param>
	/// <remarks>見た目オフセットと床補正を描画行列にだけ加え、モデルと影で共有する。</remarks>
	void Draw(World &world, Renderer &renderer, int width, int height) const;

  private:
	/// <summary>展示キャラクターの指定モーションを先頭から再生する。</summary>
	/// <param name="world">展示用World。</param>
	/// <param name="motionId">再生するモーションID。</param>
	/// <returns>展示キャラクターに再生を設定できた場合はtrue。</returns>
	bool StartMotion(World &world, const std::string &motionId);

	// 演出の更新1回でカメラが周回する角度。単位はラジアン。
	static constexpr float OrbitRadiansPerFrame = 0.0025f;
	// カメラの水平周回半径。
	static constexpr float OrbitRadius = 23.0f;
	// 注視点からカメラまでの高さの差。
	static constexpr float CameraHeightAboveTarget = 7.0f;
	// カメラの注視点のワールドY座標。
	static constexpr float TargetHeight = 5.0f;
	// カメラの現在の周回角度。単位はラジアン。
	float angle = 0.0f;
	// 待機の先頭姿勢を床面に合わせる描画用のY補正。
	float neutralFloorY = 0.0f;
	// 次の攻撃を始めるまでの待機時間。単位はフレーム。
	int waitFrames = 120;
	// 待機を開始してからの経過フレーム数。
	int elapsedWaitFrames = 0;
	// 現在の攻撃演出が終わるまでの残りフレーム数。
	int attackFramesRemaining = 0;
	// 次に再生を試す技の配列位置。
	size_t nextAttackIndex = 0;
	// 攻撃演出の再生中ならtrue。falseの間は待機を進める。
	bool attackPlaying = false;
	// 攻撃再生時の基準姿勢などを決めるために渡す技データ。
	AttackData currentAttack;
	// タイトル演出で順番に再生を試す技一覧。
	std::vector<AttackData> attacks;
};
