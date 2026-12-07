#pragma once

// 異なるコンポーネントをGameObjectの同一配列で保持するための基底型。
struct Component
{
	/// <summary>基底型を通じた破棄で、実際のコンポーネントのデータを解放する。</summary>
	virtual ~Component() = default;
};
