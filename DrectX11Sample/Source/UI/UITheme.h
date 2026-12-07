#pragma once

#include <SimpleMath.h>

#include <string_view>

namespace GameUI
{
	/// <summary>
	/// 画面間で共有する色と余白の基準値。
	/// </summary>
	struct Theme
	{
		// 通常パネルの背景に使う素材ID。
		static constexpr std::string_view PanelImage = "panel";
		// ヘッダー帯の背景に使う素材ID。
		static constexpr std::string_view HeaderImage = "header";
		// 再生操作欄の背景に使う素材ID。
		static constexpr std::string_view PlaybackPanelImage = "playback_panel";
		// ラベルの背景に使う素材ID。
		static constexpr std::string_view LabelBackgroundImage = "label_background";
		// セクション見出しのアクセントに使う素材ID。
		static constexpr std::string_view SectionAccentImage = "section_accent";
		// ヘッダーのアクセントに使う素材ID。
		static constexpr std::string_view HeaderAccentImage = "header_accent";
		// 通常ボタンの背景に使う素材ID。
		static constexpr std::string_view ButtonImage = "button";
		// 強調ボタンの背景に使う素材ID。
		static constexpr std::string_view PrimaryButtonImage = "button_primary";
		// 文字入力欄の背景に使う素材ID。
		static constexpr std::string_view TextFieldImage = "panel";
		// 数値入力欄の背景に使う素材ID。
		static constexpr std::string_view NumericFieldImage = "number_field";
		// ドロップダウンの矢印に使う素材ID。
		static constexpr std::string_view DropdownArrowImage = "down";
		// 未チェックの図柄に使う素材ID。
		static constexpr std::string_view CheckboxOffImage = "checkbox_off";
		// チェック済みの図柄に使う素材ID。
		static constexpr std::string_view CheckboxOnImage = "checkbox_on";

		static constexpr float BaseSpacing = 8.0f;
		static constexpr float PanelPadding = 16.0f;
		static constexpr float BorderThickness = 1.0f;

		// 画面全体の基調色。
		static const DirectX::SimpleMath::Color Background;
		// パネルと通常ボタンの面。
		static const DirectX::SimpleMath::Color Surface;
		// 通常状態の境界線。
		static const DirectX::SimpleMath::Color Border;
		// 選択や操作位置を示す強調色。
		static const DirectX::SimpleMath::Color Accent;
		// ポインターが重なった状態。
		static const DirectX::SimpleMath::Color Hover;
		// 押下中の状態。
		static const DirectX::SimpleMath::Color Pressed;
		// 操作できない状態。
		static const DirectX::SimpleMath::Color Disabled;
		// キーボードフォーカスの境界線。
		static const DirectX::SimpleMath::Color Focus;
		// 素材の上へ重ねるホバー色。
		static const DirectX::SimpleMath::Color HoverOverlay;
		// 素材の上へ重ねる押下色。
		static const DirectX::SimpleMath::Color PressedOverlay;
		// 通常状態の文字色。
		static const DirectX::SimpleMath::Color Text;
		// 強調ボタン上の文字色。
		static const DirectX::SimpleMath::Color PrimaryText;
		// 無効状態の文字色。
		static const DirectX::SimpleMath::Color DisabledText;
	};
}
