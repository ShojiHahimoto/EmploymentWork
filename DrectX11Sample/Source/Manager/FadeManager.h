#pragma once

class FadeManager
{
public:
	/// <summary>共通のフェードマネージャーを取得する。</summary>
	/// <returns>フェードマネージャーの参照。</returns>
	static FadeManager& GetInstance();
	/// <summary>進行中のフェードを上書きし、指定された不透明度の変化を開始する。</summary>
	/// <param name="from">黒の開始時の不透明度。</param>
	/// <param name="to">黒の終了時の不透明度。</param>
	/// <param name="frames">フェードにかけるフレーム数。0なら即時に切り替える。</param>
	void Start(float from, float to, int frames);
	/// <summary>進行中のフェードを1フレーム進める。</summary>
	void Update();
	/// <summary>フェードが終了時の不透明度に達したか確認する。</summary>
	/// <returns>フェードが完了していればtrue。</returns>
	bool IsFinished() const;
	/// <summary>現在のフェードの不透明度を取得する。</summary>
	/// <returns>現在の黒の不透明度。</returns>
	float GetOpacity() const;
	/// <summary>現在の不透明度で、シーンの上に黒を重ねて描画する。</summary>
	/// <param name="width">画面の幅（ピクセル）。</param>
	/// <param name="height">画面の高さ（ピクセル）。</param>
	void Draw(int width, int height) const;

private:
	FadeManager() = default;
	FadeManager(const FadeManager&) = delete;
	FadeManager& operator=(const FadeManager&) = delete;

	// フェード開始時の黒の不透明度。0が透明、1が不透明。
	float startOpacity = 0.0f;
	// フェード完了後に保持する黒の不透明度。
	float endOpacity = 0.0f;
	// フェードに使う総フレーム数。0は即時反映。
	int duration = 0;
	// 現在のフェードで経過した更新フレーム数。
	int elapsed = 0;
};
