#include "Manager/FadeManager.h"
#include "Core/Renderer.h"

#include <algorithm>
#include <cmath>

/// <summary>共通のフェードマネージャーを取得する。</summary>
/// <returns>フェードマネージャーの参照。</returns>
FadeManager& FadeManager::GetInstance()
{
	static FadeManager instance;
	return instance;
}

/// <summary>進行中のフェードを上書きし、指定された不透明度の変化を開始する。</summary>
/// <param name="from">黒の開始時の不透明度。</param>
/// <param name="to">黒の終了時の不透明度。</param>
/// <param name="frames">フェードにかけるフレーム数。0なら即時に切り替える。</param>
void FadeManager::Start(float from, float to, int frames)
{
	startOpacity = std::clamp(from, 0.0f, 1.0f);
	endOpacity = std::clamp(to, 0.0f, 1.0f);
	duration = std::max(0, frames);
	elapsed = 0;
}

/// <summary>進行中のフェードを1フレーム進める。</summary>
void FadeManager::Update()
{
	if (!IsFinished())
	{
		++elapsed;
	}
}

/// <summary>フェードが終了時の不透明度に達したか確認する。</summary>
/// <returns>フェードが完了していればtrue。</returns>
bool FadeManager::IsFinished() const
{
	return elapsed >= duration;
}

/// <summary>フェードを切り替えても明るさが急変しないよう、現在の不透明度を取得する。</summary>
/// <returns>現在の黒の不透明度。</returns>
float FadeManager::GetOpacity() const
{
	return IsFinished()
		? endOpacity
		: std::lerp(startOpacity, endOpacity, static_cast<float>(elapsed) / duration);
}

/// <summary>現在の不透明度で、シーンの上に黒を重ねて描画する。</summary>
/// <param name="width">画面の幅（ピクセル）。</param>
/// <param name="height">画面の高さ（ピクセル）。</param>
void FadeManager::Draw(int width, int height) const
{
	const float opacity = GetOpacity();
	if (opacity > 0.0f)
	{
		Renderer::DrawScreenRect({0, 0, width, height}, DirectX::SimpleMath::Color(0, 0, 0, opacity));
	}
}
