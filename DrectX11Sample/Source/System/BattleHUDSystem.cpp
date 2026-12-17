#include "System/BattleHUDSystem.h"

#include "Component/BattleTimerComponent.h"
#include "Component/HealthComponent.h"
#include "Component/HealthGaugeComponent.h"
#include "Component/InputHistoryComponent.h"
#include "Component/StateComponent.h"
#include "Component/TransformComponent.h"
#include "Core/GameObject.h"
#include "Core/Renderer.h"
#include "System/TransformSystem.h"
#include "Core/World.h"

#include "UI/UIRenderer.h"
#include "Data/BattleSetupData.h"
#include "System/BattleResultSystem.h"
#include "System/HitResolveSystem.h"

#include <SimpleMath.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

using namespace DirectX::SimpleMath;

namespace
{
	const Color InputHistoryBackColor(0.02f, 0.02f, 0.025f, 0.58f);
	constexpr float InputHistoryWidth = 168.0f;
	const Color InputHistoryFrameColor(0.95f, 0.95f, 0.95f, 0.88f);
	const Color InputHistoryDirectionColor(1.0f, 0.92f, 0.28f, 1.0f);

	/// <summary>
	/// float 座標から SpriteBatch 用の RECT を作成する。
	/// </summary>
	/// <param name="x">左上 X 座標。</param>
	/// <param name="y">左上 Y 座標。</param>
	/// <param name="width">矩形幅。</param>
	/// <param name="height">矩形高さ。</param>
	/// <returns>描画先 RECT。</returns>
	RECT MakeRect(float x, float y, float width, float height)
	{
		RECT rect = {};
		rect.left = static_cast<LONG>(x);
		rect.top = static_cast<LONG>(y);
		rect.right = static_cast<LONG>(x + width);
		rect.bottom = static_cast<LONG>(y + height);
		return rect;
	}

	/// <summary>
	/// HP と最大 HP から 0〜1 の表示割合を計算する。
	/// </summary>
	/// <param name="health">参照する HealthComponent。</param>
	/// <returns>HP 表示割合。</returns>
	float CalculateHealthRatio(const HealthComponent& health)
	{
		if (health.maxHp <= 0)
		{
			return 0.0f;
		}

		return std::clamp(
			static_cast<float>(health.currentHp) / static_cast<float>(health.maxHp),
			0.0f,
			1.0f);
	}


	/// <summary>
	/// タイマー残りフレームから表示用の秒数を作る。
	/// </summary>
	/// <param name="timer">参照する BattleTimerComponent。</param>
	/// <returns>0〜99 に丸めた表示秒数。</returns>
	int CalculateDisplaySeconds(const BattleTimerComponent& timer)
	{
		const int remainingFrames = std::max(0, timer.remainingFrames);
		const int seconds = (remainingFrames + 59) / 60;
		return std::clamp(seconds, 0, 99);
	}

	/// <summary>
	/// number.png の切り出しに使う 1 桁分の元サイズを取得する。
	/// </summary>
	/// <param name="numberTexture">数字スプライトシートの ShaderResourceView。</param>
	/// <param name="outSourceDigitWidth">1 桁分の元幅。</param>
	/// <param name="outSourceDigitHeight">1 桁分の元高さ。</param>
	/// <returns>数字スプライトシートとして扱える場合は true。</returns>
	bool TryGetNumberTextureMetrics(
		ID3D11ShaderResourceView* numberTexture,
		int& outSourceDigitWidth,
		int& outSourceDigitHeight)
	{
		int textureWidth = 0;
		int textureHeight = 0;
		if (!Renderer::GetTextureSize(numberTexture, textureWidth, textureHeight) || textureWidth <= 0 || textureHeight <= 0)
		{
			return false;
		}

		constexpr int digitCountInTexture = 10;
		outSourceDigitWidth = textureWidth / digitCountInTexture;
		outSourceDigitHeight = textureHeight;
		return outSourceDigitWidth > 0 && outSourceDigitHeight > 0;
	}

	/// <summary>
	/// number.png から 1 桁の数字を切り出して描画する。
	/// </summary>
	/// <param name="numberTexture">数字スプライトシートの ShaderResourceView。</param>
	/// <param name="sourceDigitWidth">1 桁分の元幅。</param>
	/// <param name="sourceDigitHeight">1 桁分の元高さ。</param>
	/// <param name="digit">描画する 0〜9 の数字。</param>
	/// <param name="x">描画先左上 X。</param>
	/// <param name="y">描画先左上 Y。</param>
	/// <param name="width">描画幅。</param>
	/// <param name="height">描画高さ。</param>
	/// <param name="color">乗算色。</param>
	void DrawNumberDigit(
		ID3D11ShaderResourceView* numberTexture,
		int sourceDigitWidth,
		int sourceDigitHeight,
		int digit,
		float x,
		float y,
		float width,
		float height,
		const Color& color)
	{
		if (digit < 0 || digit > 9)
		{
			return;
		}

		RECT source = {};
		source.left = sourceDigitWidth * digit;
		source.top = 0;
		source.right = source.left + sourceDigitWidth;
		source.bottom = sourceDigitHeight;
		Renderer::DrawTextureRegion(numberTexture, MakeRect(x, y, width, height), source, color);
	}

	/// <summary>
	/// 正の整数を number.png の数字で左から描画する。
	/// </summary>
	/// <param name="numberTexture">数字スプライトシートの ShaderResourceView。</param>
	/// <param name="sourceDigitWidth">1 桁分の元幅。</param>
	/// <param name="sourceDigitHeight">1 桁分の元高さ。</param>
	/// <param name="value">描画する整数。</param>
	/// <param name="x">描画開始 X。</param>
	/// <param name="y">描画開始 Y。</param>
	/// <param name="digitWidth">1 桁の描画幅。</param>
	/// <param name="digitHeight">1 桁の描画高さ。</param>
	/// <param name="gap">桁間の余白。</param>
	/// <param name="color">乗算色。</param>
	/// <returns>描画後の右端 X。</returns>
	float DrawInteger(
		ID3D11ShaderResourceView* numberTexture,
		int sourceDigitWidth,
		int sourceDigitHeight,
		int value,
		float x,
		float y,
		float digitWidth,
		float digitHeight,
		float gap,
		const Color& color)
	{
		const std::string text = std::to_string(std::max(0, value));
		float currentX = x;
		for (char character : text)
		{
			DrawNumberDigit(
				numberTexture,
				sourceDigitWidth,
				sourceDigitHeight,
				character - '0',
				currentX,
				y,
				digitWidth,
				digitHeight,
				color);
			currentX += digitWidth + gap;
		}

		return currentX;
	}

	/// <summary>
	/// 入力表示用の 5x7 ブロック文字パターンを取得する。
	/// </summary>
	/// <param name="glyph">取得する文字。</param>
	/// <param name="row">0〜6 の行番号。</param>
	/// <returns>5文字分の 0/1 パターン。</returns>
	const char* GetBlockGlyphRow(char glyph, int row)
	{
		static const char* blank[] =
		{
			"00000",
			"00000",
			"00000",
			"00000",
			"00000",
			"00000",
			"00000",
		};
		static const char* glyphA[] =
		{
			"01110",
			"10001",
			"10001",
			"11111",
			"10001",
			"10001",
			"10001",
		};
		static const char* glyphB[] =
		{
			"11110",
			"10001",
			"10001",
			"11110",
			"10001",
			"10001",
			"11110",
		};
		static const char* glyphF[] =
		{
			"11111",
			"10000",
			"10000",
			"11110",
			"10000",
			"10000",
			"10000",
		};
		static const char* glyphX[] =
		{
			"10001",
			"01010",
			"00100",
			"00100",
			"01010",
			"10001",
			"10001",
		};
		static const char* glyphY[] =
		{
			"10001",
			"01010",
			"00100",
			"00100",
			"00100",
			"00100",
			"00100",
		};

		const char** selectedGlyph = blank;
		switch (glyph)
		{
		case 'A':
			selectedGlyph = glyphA;
			break;
		case 'B':
			selectedGlyph = glyphB;
			break;
		case 'F':
			selectedGlyph = glyphF;
			break;
		case 'X':
			selectedGlyph = glyphX;
			break;
		case 'Y':
			selectedGlyph = glyphY;
			break;
		default:
			selectedGlyph = blank;
			break;
		}

		return selectedGlyph[std::clamp(row, 0, 6)];
	}

	/// <summary>
	/// 5x7 ブロック文字を単色矩形の集合で描画する。
	/// </summary>
	/// <param name="glyph">描画する文字。</param>
	/// <param name="x">描画先左上 X。</param>
	/// <param name="y">描画先左上 Y。</param>
	/// <param name="cellSize">1 ブロックのサイズ。</param>
	/// <param name="color">文字色。</param>
	void DrawBlockGlyph(char glyph, float x, float y, float cellSize, const Color& color)
	{
		for (int row = 0; row < 7; ++row)
		{
			const char* rowPattern = GetBlockGlyphRow(glyph, row);
			for (int column = 0; column < 5; ++column)
			{
				if (rowPattern[column] != '1')
				{
					continue;
				}

				Renderer::DrawScreenRect(
					MakeRect(
						x + static_cast<float>(column) * cellSize,
						y + static_cast<float>(row) * cellSize,
						cellSize,
						cellSize),
					color);
			}
		}
	}

	void DrawImage(ID3D11ShaderResourceView* texture, const RECT& destination, bool flip = false)
	{
		int width = 0;
		int height = 0;
		Renderer::GetTextureSize(texture, width, height);
		Renderer::DrawTextureRegion(texture, destination, {0, 0, width, height}, Color(1, 1, 1, 1), flip);
	}

	/// <summary>HP素材の斜めの内枠を基準に、各行の残量を描画する。</summary>
	void DrawHealthFill(ID3D11ShaderResourceView* texture, const RECT& bar, bool flip, float ratio)
	{
		if (ratio <= 0.0f || bar.bottom <= bar.top || bar.right <= bar.left)
		{
			return;
		}

		// HP fill PNGs share the same 768 x 48 trapezoid and vertical gradient.
		constexpr float assetWidth = 768.0f;
		constexpr float assetHeight = 48.0f;
		const float barWidth = static_cast<float>(bar.right - bar.left);
		const float barHeight = static_cast<float>(bar.bottom - bar.top);
		for (long y = bar.top; y < bar.bottom; ++y)
		{
			const float sourceY = (static_cast<float>(y - bar.top) + 0.5f) * assetHeight / barHeight;
			if (sourceY < 6.0f || sourceY >= 40.0f)
			{
				continue;
			}

			const float t = (sourceY - 6.0f) / 34.0f;
			const float innerStart = (9.0f + 22.0f * t) * barWidth / assetWidth;
			const float innerEnd = (736.0f + 21.0f * t) * barWidth / assetWidth;
			const long fullStart = static_cast<long>(std::lround(innerStart));
			const long end = std::max(fullStart + 1, static_cast<long>(std::lround(innerEnd)));
			const long start = std::clamp(
				static_cast<long>(std::lround(std::lerp(innerEnd, innerStart, ratio))), fullStart, end - 1);
			const long sampleY = static_cast<long>(sourceY);
			const RECT destination = flip ? RECT{bar.right - end, y, bar.right - start, y + 1}
				: RECT{bar.left + start, y, bar.left + end, y + 1};
			Renderer::DrawTextureRegion(texture, destination, {384, sampleY, 385, sampleY + 1}, Color(1, 1, 1, 1));
		}
	}

	void DrawAttackButtons(uint32_t mask, float x, float y, const BattleHUDSystem::Textures& textures)
	{
		constexpr uint32_t masks[] = {InputHistoryAttackMask::AttackA, InputHistoryAttackMask::AttackB,
			InputHistoryAttackMask::AttackX, InputHistoryAttackMask::AttackY};
		for (size_t index = 0; index < std::size(masks); ++index)
		{
			if (mask & masks[index])
			{
				DrawImage(textures[9 + index], MakeRect(x, y, 20, 20));
				x += 24.0f;
			}
		}
	}

	/// <summary>
	/// 入力表示履歴の 1 行を描画する。
	/// </summary>
	/// <param name="entry">描画する圧縮入力履歴。</param>
	/// <param name="numberTexture">数字スプライトシートの ShaderResourceView。</param>
	/// <param name="sourceDigitWidth">1 桁分の元幅。</param>
	/// <param name="sourceDigitHeight">1 桁分の元高さ。</param>
	/// <param name="x">行の左上 X。</param>
	/// <param name="y">行の左上 Y。</param>
	void DrawInputHistoryEntry(
		const InputDisplayHistoryEntry& entry,
		const BattleHUDSystem::Textures& textures,
		ID3D11ShaderResourceView* numberTexture,
		int sourceDigitWidth,
		int sourceDigitHeight,
		float x,
		float y)
	{
		constexpr float rowHeight = 24.0f;
		constexpr float digitWidth = 12.0f;
		constexpr float digitHeight = 17.0f;
		constexpr float digitGap = 1.0f;

		Renderer::DrawScreenRect(MakeRect(x, y, InputHistoryWidth, rowHeight), InputHistoryBackColor);

		float currentX = x + 6.0f;
		const float contentY = y + 3.0f;
		currentX = DrawInteger(
			numberTexture,
			sourceDigitWidth,
			sourceDigitHeight,
			std::clamp(entry.holdFrames, 1, InputHistoryComponent::MaxDisplayHoldFrames),
			currentX,
			contentY,
			digitWidth,
			digitHeight,
			digitGap,
			InputHistoryFrameColor);

		DrawBlockGlyph('F', currentX + 2.0f, y + 5.0f, 1.6f, InputHistoryFrameColor);
		currentX += 16.0f;

		DrawNumberDigit(
			numberTexture,
			sourceDigitWidth,
			sourceDigitHeight,
			std::clamp(entry.direction, 1, 9),
			currentX,
			contentY,
			digitWidth,
			digitHeight,
			InputHistoryDirectionColor);
		currentX += 22.0f;

		DrawAttackButtons(entry.attackPressMask, currentX, y + 2.0f, textures);
	}

	/// <summary>
	/// 指定 Player の入力表示履歴をゲームビュー上に描画する。
	/// </summary>
	/// <param name="world">Player と InputHistoryComponent を保持する World。</param>
	/// <param name="playerIndex">表示対象の Player 番号。</param>
	/// <param name="numberTexture">数字スプライトシートの ShaderResourceView。</param>
	/// <param name="sourceDigitWidth">1 桁分の元幅。</param>
	/// <param name="sourceDigitHeight">1 桁分の元高さ。</param>
	void DrawInputHistoryForPlayer(
		const World& world,
		int playerIndex,
		float startX,
		float startY,
		const BattleHUDSystem::Textures& textures,
		ID3D11ShaderResourceView* numberTexture,
		int sourceDigitWidth,
		int sourceDigitHeight)
	{
		const GameObjectId playerId = world.GetBattlePlayerId(playerIndex);
		const InputHistoryComponent* inputHistory = world.GetComponent<InputHistoryComponent>(playerId);
		if (!inputHistory || inputHistory->displayEntryCount <= 0)
		{
			return;
		}

		constexpr float rowGap = 4.0f;
		constexpr float rowHeight = 24.0f;
		const int entryCount = std::min(
			inputHistory->displayEntryCount,
			InputHistoryComponent::DisplayHistoryEntryCount);

		for (int index = 0; index < entryCount; ++index)
		{
			const float y = startY + static_cast<float>(index) * (rowHeight + rowGap);
			DrawInputHistoryEntry(
				inputHistory->displayEntries[static_cast<size_t>(index)],
				textures,
				numberTexture,
				sourceDigitWidth,
				sourceDigitHeight,
				startX,
				y);
		}
	}

	/// <summary>
	/// 操作する選手の入力履歴を画面の両端に描画する。
	/// </summary>
	/// <param name="world">Player と InputHistoryComponent を保持する World。</param>
	/// <param name="numberTexture">数字スプライトシートの ShaderResourceView。</param>
	void DrawInputHistories(const World& world, ID3D11ShaderResourceView* numberTexture,
		const BattleHUDSystem::Textures& textures, float width, float startY, const BattleSetup::BattleSetupData& setup)
	{
		int sourceDigitWidth = 0;
		int sourceDigitHeight = 0;
		if (!TryGetNumberTextureMetrics(numberTexture, sourceDigitWidth, sourceDigitHeight))
		{
			return;
		}

		constexpr float margin = 24.0f;
		for (int side = 0; side < World::BattlePlayerCount; ++side)
		{
			if (setup.players[side].cpuControlled)
			{
				continue;
			}

			const float x = side == 0 ? margin : width - margin - InputHistoryWidth;
			DrawInputHistoryForPlayer(world, side, x, startY, textures, numberTexture, sourceDigitWidth, sourceDigitHeight);
		}
	}
}

namespace
{
	/// <summary>被弾側のHPバー下にコンボ数を描画する。</summary>
	/// <param name="texture">0から9まで横に並ぶ数字テクスチャ。</param>
	/// <param name="health">表示するコンボ数と残り時間。</param>
	/// <param name="right">右側のHPバーに揃える場合はtrue。</param>
	/// <param name="width">画面幅。</param>
	/// <param name="scale">基準解像度に対する倍率。</param>
	void DrawComboCount(ID3D11ShaderResourceView* texture, const HealthComponent& health,
		bool right, float width, float scale)
	{
		// 2ヒット以上の数字が残っている場合だけ描く。
		if (!texture || health.displayComboHits < 2 || health.comboDisplayFrames <= 0)
		{
			return;
		}

		// HPバーの外側に揃え、右側も数字列は左から右に描く。
		const auto digits = std::to_string(health.displayComboHits);
		const float digitWidth = 56.0f * scale;
		const float inset = 86.0f * scale;
		float x = right ? width - inset - digitWidth * static_cast<float>(digits.size()) : inset;

		// 表示時間の末尾だけ透明度を下げる。
		const float alpha = std::min(1.0f, static_cast<float>(health.comboDisplayFrames) /
			HitResolveSystem::ComboFadeFrames);
		for (const char digit : digits)
		{
			DrawNumberDigit(texture, 192, 216, digit - '0', x, 112.0f * scale,
				digitWidth, 63.0f * scale, Color(1, 1, 1, alpha));
			x += digitWidth;
		}
	}
}

void BattleHUDSystem::Update(World& world, int screenWidth, int screenHeight, bool holdDamage)
{
	(void)screenHeight;

	// 対戦オブジェクトからUIだけを選び、保持する表示データに応じて更新する。
	for (GameObject& object : world.GetGameObjects())
	{
		if (object.tag != GameObjectTag::UI)
		{
			continue;
		}

		UpdateUIObject(world, object, screenWidth, holdDamage);
	}
}

void BattleHUDSystem::Draw(Renderer& renderer, const World& world, int screenWidth, int screenHeight,
	ID3D11ShaderResourceView* numberTexture, const Textures& textures, const std::array<int, 2>& roundPoints,
	bool isBattle, bool showCombos, const BattleSetup::BattleSetupData& setup)
{
	// 基準解像度から倍率を求め、タイマー用の中央幅を空けて左右のHPバーを配置する。
	const float width = static_cast<float>(screenWidth);
	const float scale = std::min(width / 1600.0f, screenHeight / 900.0f);
	const float center = width * 0.5f;
	const float timerHalf = 64.0f * scale;
	const float barInset = 86.0f * scale;
	const float barWidth = center - timerHalf - barInset;
	std::vector<GameUI::DrawCommand> labels;

	for (const auto& object : world.GetGameObjects())
	{
		if (const auto* gauge = world.GetComponent<HealthGaugeComponent>(object.id))
		{
			// 枠、被ダメージの範囲、現在HPの順に重ね、減った分だけ黄色を見せる。
			const bool right = gauge->targetPlayerIndex == 1;
			const float barX = right ? center + timerHalf : barInset;
			const RECT bar = MakeRect(barX, 53.0f * scale, barWidth, 47.0f * scale);
			DrawImage(textures[0], bar, right);
			DrawHealthFill(textures[3], bar, right, gauge->damageRatio);
			DrawHealthFill(textures[right ? 2 : 1], bar, right, gauge->healthRatio);

			// 各プレイヤーの外側にネームプレートと顔を置き、文字の描画を予約する。
			const float plateWidth = 270.0f * scale;
			DrawImage(textures[right ? 13 : 4], MakeRect(right ? width - plateWidth : 0.0f,
				18.0f * scale, plateWidth, 80.0f * scale));
			DrawImage(textures[right ? 6 : 5], MakeRect(right ? width - 90.0f * scale : 14.0f * scale,
				20.0f * scale, 76.0f * scale, 76.0f * scale));

			GameUI::DrawCommand label;
			label.type = GameUI::DrawCommandType::Text;
			label.bounds = MakeRect(right ? width - 247.0f * scale : 87.0f * scale,
				18.0f * scale, 160.0f * scale, 36.0f * scale);
			label.text = right ? L"Player 2" : L"Player 1";
			label.fontSize = 24.0f * scale;
			label.bold = true;
			label.horizontalAlignment = GameUI::TextHorizontalAlignment::Center;
			labels.push_back(label);

			// 通常対戦だけ、獲得数に応じて中央寄りのマークを埋める。
			for (int mark = 0; isBattle && mark < 2; ++mark)
			{
				const float inset = (25.0f + mark * 34.0f) * scale;
				const float x = right ? center + timerHalf + inset : center - timerHalf - inset - 30.0f * scale;
				const int textureIndex = mark < roundPoints[right ? 1 : 0] ? 14 : 7;
				DrawImage(textures[textureIndex], MakeRect(x, 19.0f * scale, 30.0f * scale, 30.0f * scale));
			}
		}

		if (const auto* timer = world.GetComponent<BattleTimerComponent>(object.id); isBattle && timer)
		{
			// 残り秒数を2桁以上にそろえ、数字列全体を中央に置く。
			const int seconds = CalculateDisplaySeconds(*timer);
			const std::string digits = seconds < 10 ? "0" + std::to_string(seconds) : std::to_string(seconds);
			const float digitWidth = 61.0f * scale;
			float x = center - digitWidth * static_cast<float>(digits.size()) * 0.5f;
			for (const char digit : digits)
			{
				DrawNumberDigit(textures[8], 128, 144, digit - '0', x, 33.0f * scale,
					digitWidth, 69.0f * scale, Color(1, 1, 1, 1));
				x += digitWidth;
			}
		}
	}

	// HPバー直下に数字を置き、さらに下にあるトレーニングの入力履歴と分ける。
	if (showCombos)
	{
		for (int side = 0; side < World::BattlePlayerCount; ++side)
		{
			if (const auto* health = world.GetComponent<HealthComponent>(world.GetBattlePlayerId(side)))
			{
				DrawComboCount(textures.back(), *health, side == 1, width, scale);
			}
		}
	}

	// トレーニングだけ、画面左右の操作側に履歴を出す。
	if (!isBattle)
	{
		DrawInputHistories(world, numberTexture, textures, width, screenHeight * 0.27f, setup);
	}
	GameUI::UIRenderer::Draw(renderer, labels);
}

void BattleHUDSystem::DrawPauseMenu(Renderer& renderer, int width, int height, bool isBattle, int selectedIndex)
{
	const wchar_t* labels[] = {L"再開", isBattle ? L"バトルをやり直す" : L"位置を交代",
		L"キャラクター選択に戻る", L"タイトルに戻る"};
	const float scale = std::min(width / 1600.0f, height / 900.0f);
	const float buttonWidth = 400.0f * scale;
	const float buttonHeight = 58.0f * scale;
	const float step = 70.0f * scale;
	const float firstY = (height - (buttonHeight + 3.0f * step)) * 0.5f;
	std::vector<GameUI::DrawCommand> commands;
	for (int index = 0; index < 4; ++index)
	{
		const bool focused = index == selectedIndex;
		GameUI::DrawCommand button;
		button.type = GameUI::DrawCommandType::NineSliceImage;
		button.bounds = MakeRect((width - buttonWidth) * 0.5f, firstY + index * step, buttonWidth, buttonHeight);
		button.imageId = focused ? "button_primary" : "button";
		commands.push_back(button);

		GameUI::DrawCommand label;
		label.type = GameUI::DrawCommandType::Text;
		label.bounds = button.bounds;
		label.text = labels[index];
		label.fontSize = 27.0f * scale;
		label.bold = true;
		label.horizontalAlignment = GameUI::TextHorizontalAlignment::Center;
		label.color = focused ? Color(1, 1, 1, 1) : Color(0.09f, 0.1f, 0.12f, 1);
		commands.push_back(label);
	}
	GameUI::UIRenderer::Draw(renderer, commands);
}

void BattleHUDSystem::DrawResultMenu(Renderer& renderer, int width, int height,
	const BattleSetup::BattleSetupData& setup, const BattleResultMenu& menu)
{
	constexpr const wchar_t* labels[] = {L"再戦", L"キャラ選択に戻る", L"タイトルに戻る"};
	const float scale = std::min(width / 1600.0f, height / 900.0f);
	const float buttonWidth = 298.0f * scale;
	const float buttonHeight = 58.0f * scale;
	std::vector<GameUI::DrawCommand> commands;
	for (size_t side = 0; side < menu.players.size(); ++side)
	{
		if (setup.players[side].cpuControlled)
		{
			continue;
		}

		const auto& player = menu.players[side];
		const float center = width * (side == 0 ? 0.15f : 0.85f);
		for (int index = 0; index < 3; ++index)
		{
			const bool focused = index == player.cursor;
			const float y = height * 0.49f + index * 69.0f * scale;
			GameUI::DrawCommand button;
			button.type = GameUI::DrawCommandType::NineSliceImage;
			button.bounds = MakeRect(center - buttonWidth * 0.5f, y, buttonWidth, buttonHeight);
			button.imageId = focused ? "button_primary" : "button";
			const float opacity = player.confirmed && !focused ? 0.5f : 1.0f;
			button.color = Color(1, 1, 1, opacity);
			commands.push_back(button);

			GameUI::DrawCommand label;
			label.type = GameUI::DrawCommandType::Text;
			label.bounds = button.bounds;
			label.text = labels[index];
			label.fontSize = 25.0f * scale;
			label.bold = true;
			label.horizontalAlignment = GameUI::TextHorizontalAlignment::Center;
			label.color = focused ? Color(1, 1, 1, 1) : Color(0.09f, 0.1f, 0.12f, opacity);
			commands.push_back(label);

			if (focused && player.confirmed)
			{
				GameUI::DrawCommand border;
				border.type = GameUI::DrawCommandType::StrokeRectangle;
				border.bounds = button.bounds;
				border.color = Color(1.0f, 0.82f, 0.38f, 1.0f);
				border.strokeWidth = 2.0f * scale;
				commands.push_back(border);
			}
		}
	}

	GameUI::UIRenderer::Draw(renderer, commands);
}

void BattleHUDSystem::UpdateUIObject(World& world, GameObject& object, int screenWidth, bool holdDamage)
{
	if (HealthGaugeComponent* gauge = world.GetComponent<HealthGaugeComponent>(object.id))
	{
		UpdateHealthGauge(world, object, *gauge, screenWidth, holdDamage);
	}

	// BattleTimerComponent は BattleResultSystem が残りフレームを更新する。
	// HUD側では描画時に読むだけなので、ここでは更新処理を持たせない。
}

void BattleHUDSystem::UpdateHealthGauge(World& world, GameObject& object, HealthGaugeComponent& gauge, int screenWidth,
	bool holdDamage)
{
	// UI自身の座標と、対象プレイヤーの現在HPを取得する。
	TransformComponent* transform = world.GetTransform(object.id);
	if (!transform)
	{
		return;
	}

	const GameObjectId targetPlayerId = world.GetBattlePlayerId(gauge.targetPlayerIndex);
	const HealthComponent* health = world.GetComponent<HealthComponent>(targetPlayerId);
	if (!health)
	{
		return;
	}

	// 実HPを反映し、保持中の黄色は対戦側が記録した蓄積開始時のHPまで描く。
	const float currentRatio = CalculateHealthRatio(*health);
	if (!gauge.initialized)
	{
		gauge.healthRatio = currentRatio;
		gauge.damageRatio = currentRatio;
		gauge.initialized = true;
	}
	else
	{
		gauge.healthRatio = currentRatio;
		if (holdDamage && HitResolveSystem::ShouldHoldDamage(world, targetPlayerId))
		{
			const float startRatio = static_cast<float>(health->damageGroupStartHp) /
				static_cast<float>(std::max(1, health->maxHp));
			gauge.damageRatio = std::clamp(startRatio, currentRatio, 1.0f);
		}
		else
		{
			gauge.damageRatio = gauge.healthRatio;
		}
	}

	// プレイヤー側の画面端を基準にUIの座標と表示寸法を反映する。
	const float x = gauge.targetPlayerIndex == 0
		? gauge.horizontalMargin
		: static_cast<float>(screenWidth) - gauge.horizontalMargin - gauge.maxWidth;
	const Vector3 position(x, gauge.top, 0.0f);
	const Vector3 scale(gauge.maxWidth, gauge.height, 1.0f);
	TransformSystem::SetLocalPosition(*transform, position);
	TransformSystem::SetLocalScale(*transform, scale);
}
