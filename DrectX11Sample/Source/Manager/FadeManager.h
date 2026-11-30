#pragma once

class FadeManager
{
public:
	static FadeManager& GetInstance();
	void Start(float from, float to, int frames);
	void Update();
	bool IsFinished() const;
	float GetOpacity() const;
	void Draw(int width, int height) const;

private:
	FadeManager() = default;
	FadeManager(const FadeManager&) = delete;
	FadeManager& operator=(const FadeManager&) = delete;

	float startOpacity = 0.0f;
	float endOpacity = 0.0f;
	int duration = 0;
	int elapsed = 0;
};
