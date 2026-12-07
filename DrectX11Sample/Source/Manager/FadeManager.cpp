#include "Manager/FadeManager.h"
#include "Core/Renderer.h"

#include <algorithm>
#include <cmath>

FadeManager& FadeManager::GetInstance()
{
	static FadeManager instance;
	return instance;
}

void FadeManager::Start(float from, float to, int frames)
{
	// 不透明度は0〜1、時間は0以上に揃え、新しいフェードの先頭へ戻す。
	startOpacity = std::clamp(from, 0.0f, 1.0f);
	endOpacity = std::clamp(to, 0.0f, 1.0f);
	duration = std::max(0, frames);
	elapsed = 0;
}

void FadeManager::Update()
{
	if (!IsFinished())
	{
		++elapsed;
	}
}

bool FadeManager::IsFinished() const
{
	return elapsed >= duration;
}

float FadeManager::GetOpacity() const
{
	// 進行中は経過割合で補間する。0フレーム指定を含む完了状態では終了値を返す。
	return IsFinished()
		? endOpacity
		: std::lerp(startOpacity, endOpacity, static_cast<float>(elapsed) / duration);
}

void FadeManager::Draw(int width, int height) const
{
	// 黒が見える場合だけ、現在の不透明度で画面全体に重ねる。
	const float opacity = GetOpacity();
	if (opacity > 0.0f)
	{
		Renderer::DrawScreenRect({0, 0, width, height}, DirectX::SimpleMath::Color(0, 0, 0, opacity));
	}
}
