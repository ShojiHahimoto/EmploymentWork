#include "UI/CustomizeEditorUI.h"
#include "Customize/AttackResourceRules.h"
#pragma execution_character_set("utf-8")
#include "Controller/CustomizeMotionEditorController.h"
#include "Controller/CustomizePreviewController.h"
#include "Core/Renderer.h"
#include "Input/UIInputSystem.h"
#include "UI/UIRenderer.h"
#include "UI/UITheme.h"

#include <algorithm>
#include <chrono>
#include <limits>

namespace
{
// この総フレーム数以上では数字だけ5刻みにする。目盛り線は各フレームに残す。
constexpr int TimelineSparseLabelThreshold = 35;
struct AttackEditorRegions
{
	int split = 0;
	int previewBottom = 0;
	int timelineTop = 0;
	RECT previewPanel{};
	RECT preview{};
};

/// <summary>承認レイアウトの比率からプレビュー・操作欄・Timelineの境界を求める。</summary>
AttackEditorRegions MakeRegions(int width, int height)
{
	AttackEditorRegions result;
	result.split = std::max(1, width * 60 / 100);
	result.previewBottom = std::max(1, height * 68 / 100);
	result.timelineTop = std::max(result.previewBottom + 1, height * 77 / 100);
	result.previewPanel = {8, height * 8 / 100 + 4, std::max(9, result.split - 8),
						   std::max(9, result.previewBottom - 8)};
	constexpr int inset = 10;
	result.preview = {result.previewPanel.left + inset, result.previewPanel.top + inset,
					  std::max(result.previewPanel.left + inset + 1, result.previewPanel.right - inset),
					  std::max(result.previewPanel.top + inset + 1, result.previewPanel.bottom - inset)};
	return result;
}

constexpr AttackHeight Heights[] = {AttackHeight::High, AttackHeight::Mid, AttackHeight::Low};
constexpr HitReactionType Reactions[] = {HitReactionType::Normal, HitReactionType::Down, HitReactionType::Burst,
										 HitReactionType::HardBurst};
constexpr AttackCommandId Commands[] = {AttackCommandId::None,			AttackCommandId::Hadouken,
										AttackCommandId::Tatsumaki,		AttackCommandId::Shoryuu,
										AttackCommandId::Yoga,			AttackCommandId::ReverseYoga,
										AttackCommandId::FullRotate,
										};

/// <summary>列挙値を表示用番号へ変換する。</summary>
/// <param name="values">表示順の値。</param>
/// <param name="value">探す値。</param>
/// <returns>一致する番号。未知の値は先頭。</returns>
template <class T, size_t N> int IndexOf(const T (&values)[N], const T &value)
{
	const auto found = std::find(std::begin(values), std::end(values), value);

	return found == std::end(values) ? 0 : static_cast<int>(found - std::begin(values));
}
} // namespace

GameUI::Root::EditInteraction CustomizeEditorUI::GetEditInteraction() const
{
	auto interaction = root.GetEditInteraction();

	if (timelineKeyMoved || interaction.id.starts_with("text/preset/"))
	{
		return {};
	}

	return interaction;
}

bool CustomizeEditorUI::IsMovementSelected() const
{
	return movementSelected;
}

bool CustomizeEditorUI::AreMarkersVisible() const
{
	return showMarkers;
}

bool CustomizeEditorUI::IsGhostVisible() const
{
	return showGhost;
}

const std::vector<RECT> &CustomizeEditorUI::PreviewToolbarExclusions() const
{
	return previewToolbarRects;
}

void CustomizeEditorUI::Reset()
{
	root = GameUI::Root{};
	scroll = 0;
	timelineDragging = false;
	draggedKeyFrame = -1;
	keyDragStarted = false;
	timelineKeyMoved = false;
	movementSelected = false;
	presetPanelMode = 0;
	presetName.clear();
	presetPanelBounds = {};
	pastePanelOpen = false;
	mirrorPanelOpen = false;
	mirrorRightToLeft = true;
	mirrorParts.fill(false);
	message.clear();
	previewToolbarRects.clear();
}

std::string CustomizeEditorUI::UserNotification(const std::string &status)
{
	if (status.empty())
	{
		return {};
	}

	if (status.starts_with("Saved pose preset:"))
	{
		return "ポーズプリセットを保存しました。";
	}

	if (status.starts_with("Applied pose preset:"))
	{
		return "ポーズプリセットを適用しました。";
	}

	if (status == "Preset name is empty.")
	{
		return "プリセット名を入力してください。";
	}

	if (status == "Preset display name already exists.")
	{
		return "同じ名前のプリセットが存在します。";
	}

	if (status.find("failed") != std::string::npos || status.find("Failed") != std::string::npos)
	{
		return "処理に失敗しました。内容を確認して再度お試しください。";
	}

	if (status.find("requires") != std::string::npos || status.starts_with("Add a "))
	{
		return "編集するフレームにキーフレームを追加してください。";
	}

	// 日本語で用意した利用者向け通知だけはそのまま表示する。読み込み進捗等の英語は隠す。
	if (static_cast<unsigned char>(status.front()) >= 0x80)
	{
		return status;
	}

	return {};
}

RECT CustomizeEditorUI::PreviewRegion(int width, int height)
{
	return MakeRegions(width, height).preview;
}

void CustomizeEditorUI::DrawBackdrop(Renderer &renderer, int width, int height) const
{

	const AttackEditorRegions regions = MakeRegions(width, height);
	Renderer::DrawScreenRect({0, 0, width, height}, DirectX::SimpleMath::Color(0.965f, 0.972f, 0.978f, 1.0f));

	// 3D描画の前に枠を置き、あとから描くモデルが枠の内側を使う。
	GameUI::Root backdrop;
	backdrop.BeginFrame({0, 0, width, height}, {});
	backdrop.AddPanel(
		{regions.previewPanel.left, regions.previewPanel.top, regions.previewPanel.right, regions.previewPanel.bottom},
		GameUI::Theme::PanelImage);
	backdrop.EndFrame();
	backdrop.Draw(renderer);
}

void CustomizeEditorUI::Section(const char *text)
{
	if (rowY > 0)
	{
		root.AddRule({12, rowY + 2, panelWidth - 12, rowY + 3});
	}

	rowY += 6;
	root.AddImage(std::string("section/") + text + "/accent", {12, rowY + 4, 19, rowY + 24},
				  GameUI::Theme::SectionAccentImage);
	root.AddLabel(std::string("section/") + text, {26, rowY, panelWidth - 12, rowY + 28}, text, true, 20, false, true);
	rowY += 32;
}

GameUI::Rect CustomizeEditorUI::Row(const std::string &id, const char *label)
{
	const int split = panelWidth * 25 / 100;
	root.AddLabel(id + "/label", {12, rowY, split - 8, rowY + 32}, label, true, 16);
	GameUI::Rect result{split, rowY, panelWidth - 20, rowY + 32};
	rowY += 36;

	return result;
}

void CustomizeEditorUI::Integer(const char *id, const char *label, int &value, int minimum, int maximum)
{
	root.AddIntegerInput(id, Row(id, label), value, minimum, maximum);
}

namespace
{
	/// <summary>ポイント背景と、基準からの変化に応じた色の数値を表示する。</summary>
	void AddResourceBadge(GameUI::Root& root, const std::string& id, const GameUI::Rect& bounds,
		int points, int basePoints, bool withinTwoSteps)
	{
		using DirectX::SimpleMath::Color;
		const Color color = withinTwoSteps || points == basePoints ? Color(1, 1, 1, 1)
			: points < basePoints ? Color(0.60f, 0.94f, 0.42f, 1) : Color(1, 0.48f, 0.43f, 1);
		root.AddNineSliceImage(id + "/background", bounds, "resource_badge");
		root.AddLabel(id, bounds, std::to_string(points) + " pt", true, 14, true, true, color);
	}

	/// <summary>配点が変わる区切りを数え、3段階目から消費に応じて色を変える。</summary>
	void AddParameterResource(GameUI::Root& root, const std::string& id, const GameUI::Rect& bounds,
		int value, int points, const AttackResourceRule& rule)
	{
		const auto delta = static_cast<long long>(value) - rule.baseValue;
		const auto steps = delta < 0 ? 1 + (-delta - 1) / rule.step : delta / rule.step;
		AddResourceBadge(root, id, bounds, points, rule.basePoints, steps <= 2);
	}
}

void CustomizeEditorUI::BuildResourceSummary(const AttackResourceCost& cost, int left, int top, int right)
{
	// 合計と上限を表示し、超過時は文字でも区別する。
	using DirectX::SimpleMath::Color;
	const bool over = cost.used > cost.limit;
	const Color textColor = over ? Color(1, 0.48f, 0.43f, 1) : Color(1, 1, 1, 1);
	root.AddNineSliceImage("resource/summary", {left, top, right, top + 60}, "resource_panel");
	root.AddLabel("resource/title", {left + 12, top + 2, right, top + 32},
		"総リソース", true, 17, false, true, Color(1, 1, 1, 1));
	std::string usage = std::to_string(cost.used) + " / " + std::to_string(cost.limit) + " pt";
	if (over)
	{
		usage += "  超過 +" + std::to_string(cost.used - cost.limit);
	}
	root.AddLabel("resource/usage", {left + 110, top + 2, right - 8, top + 32},
		usage, true, 16, true, true, textColor);

	// ゲージは上限で止め、消費ゼロの場合は下地だけを表示する。
	const int trackLeft = left + 12;
	const int trackRight = right - 12;
	const int fillWidth = static_cast<int>((trackRight - trackLeft)
		* std::clamp(static_cast<double>(cost.used) / cost.limit, 0.0, 1.0));
	root.AddNineSliceImage("resource/track", {trackLeft, top + 36, trackRight, top + 51}, "resource_track");
	if (fillWidth > 0)
	{
		root.AddNineSliceImage("resource/fill", {trackLeft, top + 36, trackLeft + fillWidth, top + 51}, "resource_fill");
	}
}

void CustomizeEditorUI::BuildParameters(CustomizeAttackCategory category, const AttackResourceCost* cost)
{
	auto &data = edit.attackData;
	// 共通投げは既存の入力範囲を使う。
	const auto* rules = edit.throwTechFrames ? nullptr : GetAttackEditorResourceRules();
	const auto* damage = rules ? &(category == CustomizeAttackCategory::Special ? rules->specialDamage : rules->normalDamage) : nullptr;
	Section("基本設定");
	root.AddTextInput("name", Row("name", "技名"), data.displayName,
					  CustomizeAttackEditorController::AttackNameBufferSize - 1);
	const int half = panelWidth / 2;
	const int badgeWidth = cost ? 54 : 0;
	// 幅が狭いときはダメージと属性を別の行にして入力幅を保つ。
	const bool stackDamage = cost && panelWidth < 460;
	const int damageRight = stackDamage ? panelWidth - 16 : half - 8;
	root.AddLabel("damage/label", {20, rowY, 114, rowY + 32}, "ダメージ", true, 16);
	root.AddIntegerInput("damage", {114, rowY, damageRight - badgeWidth, rowY + 32}, data.damage,
						 damage ? damage->min.value_or(0) : 0,
						 damage ? damage->max.value_or(10000) : std::numeric_limits<int>::max());
	if (cost && damage)
	{
		AddParameterResource(root, "resource/damage", {damageRight - 50, rowY + 3, damageRight, rowY + 29},
			data.damage, cost->damage, *damage);
	}
	if (edit.throwTechFrames)
	{
		root.AddLabel("tech/label", {half + 8, rowY, half + 126, rowY + 32}, "投げ抜け受付", true, 16);
		root.AddIntegerInput("tech", {half + 126, rowY, panelWidth - 16, rowY + 32}, *edit.throwTechFrames, 0, 100000);
	}
	else
	{
		if (stackDamage)
		{
			rowY += 36;
		}
		const int labelLeft = stackDamage ? 20 : half + 8;
		const int inputLeft = stackDamage ? 114 : half + 104;
		root.AddLabel("height/label", {labelLeft, rowY, inputLeft, rowY + 32}, "攻撃属性", true, 16);
		root.AddDropdown("height", {inputLeft, rowY, panelWidth - 16, rowY + 32}, {"上段", "中段", "下段"}, heightIndex);
	}
	rowY += 36;
	Section("フレーム設定");
	{
		const int gap = 8;
		const int columnWidth = std::max(1, (panelWidth - 24 - gap * 2) / 3);
		const int columnX[] = {12, 12 + columnWidth + gap, 12 + (columnWidth + gap) * 2};
		const char *labels[] = {"発生", "持続", "硬直"};
		const char *ids[] = {"startup", "active", "recovery"};
		int *values[] = {&data.frame.startup, &data.frame.active, &data.frame.recovery};

		const int minimums[] = {2, 0, 0};
		const AttackResourceRule* ranges[] = {rules ? &rules->startup : nullptr,
			rules ? &rules->active : nullptr, rules ? &rules->recovery : nullptr};
		const int costs[] = {cost ? cost->startup : 0, cost ? cost->active : 0, cost ? cost->recovery : 0};

		for (int i = 0; i < 3; ++i)
		{
			root.AddLabel(std::string("frame/") + ids[i] + "/label", {columnX[i], rowY, columnX[i] + 48, rowY + 32},
						  labels[i], true, 16);
			const int inputY = rowY + (cost ? 25 : 0);
			const int inputX = columnX[i] + (cost ? 0 : 48);
			const int endX = columnX[i] + columnWidth;
			root.AddIntegerInput(ids[i], {inputX, inputY, endX - badgeWidth, inputY + 32}, *values[i],
								 ranges[i] ? ranges[i]->min.value_or(minimums[i]) : minimums[i],
								 ranges[i] ? ranges[i]->max.value_or(100000) : 100000);
			if (cost && ranges[i])
			{
				AddParameterResource(root, std::string("resource/") + ids[i],
					{endX - 50, inputY + 3, endX, inputY + 29}, *values[i], costs[i], *ranges[i]);
			}
		}

		rowY += cost ? 61 : 36;
	}

	if (edit.throwTechFrames)
	{
		return;
	}

	Section("硬直差");
	{
		// 保存時のスタンが負にならない範囲まで入力下限を引き上げる。
		const int minimumAdvantage = -GetAttackerRemainingFramesOnFirstActiveHit(data.frame);
		const int gap = 12;
		const int columnWidth = std::max(1, (panelWidth - 24 - gap) / 2);
		// 狭い場合は見出しを入力の上に置き、数値と消費の横幅を確保する。
		const bool stackLabels = cost && panelWidth < 460;
		const int inputY = rowY + (stackLabels ? 25 : 0);
		root.AddLabel("hitAdvantage/label", {12, rowY, 104, rowY + 32}, "ヒット時", true, 16);
		root.AddIntegerInput("hitAdvantage", {stackLabels ? 12 : 104, inputY, 12 + columnWidth - badgeWidth, inputY + 32}, edit.hitFrameAdvantage,
							 rules ? std::max(minimumAdvantage, rules->hitAdvantage.min.value_or(-100000)) : -100000,
							 rules ? rules->hitAdvantage.max.value_or(100000) : 100000);
		const int secondX = 12 + columnWidth + gap;
		root.AddLabel("guardAdvantage/label", {secondX, rowY, secondX + 92, rowY + 32}, "ガード時", true, 16);
		root.AddIntegerInput("guardAdvantage", {secondX + (stackLabels ? 0 : 92), inputY, secondX + columnWidth - badgeWidth, inputY + 32},
							 edit.guardFrameAdvantage,
							 rules ? std::max(minimumAdvantage, rules->guardAdvantage.min.value_or(-100000)) : -100000,
							 rules ? rules->guardAdvantage.max.value_or(100000) : 100000);
		if (cost && rules)
		{
			const int hitRight = 12 + columnWidth;
			const int guardRight = secondX + columnWidth;
			AddParameterResource(root, "resource/hit", {hitRight - 50, inputY + 3, hitRight, inputY + 29},
				edit.hitFrameAdvantage, cost->hitAdvantage, rules->hitAdvantage);
			AddParameterResource(root, "resource/guard", {guardRight - 50, inputY + 3, guardRight, inputY + 29},
				edit.guardFrameAdvantage, cost->guardAdvantage, rules->guardAdvantage);
		}
		rowY = inputY + 36;
	}
}

void CustomizeEditorUI::BuildBehavior(CustomizeAttackCategory category, const AttackResourceCost* cost)
{
	auto &data = edit.attackData;
	Section("攻撃の挙動");

	if (category == CustomizeAttackCategory::Special)
	{
		root.AddDropdown("usable", Row("usable", "技の種類"), {"地上技", "空中技"}, usableIndex);
	}
	else
	{
		root.AddLabel("usable/fixed", Row("usable", "技の種類"),
					  category == CustomizeAttackCategory::Air ? "空中技（固定）" : "地上技（固定）");
	}

	if (data.usableState == AttackUsableState::Air)
	{
		root.AddLabel("reaction/fixed", Row("reaction", "被弾の挙動"), "ノーマル（固定）", true, 16);
	}
	else
	{
		root.AddDropdown("reaction", Row("reaction", "被弾の挙動"),
						 {"ノーマル", "ダウン", "バースト", "ハードバースト"}, reactionIndex);
	}

	if (category == CustomizeAttackCategory::Special)
	{
		auto bounds = Row("command", "コマンド");
		if (const auto* rules = GetAttackEditorResourceRules(); cost && rules)
		{
			const int right = bounds.right;
			bounds.right -= 96;
			root.AddLabel("resource/command", {right - 92, bounds.top, right, bounds.bottom},
				"上限 +" + std::to_string(cost->limit - rules->baseLimit), true, 15, true, true);
		}
		root.AddDropdown("command", bounds,
						 {"なし", "波動", "竜巻", "昇竜", "ヨガ", "逆ヨガ", "一回転"},
						 commandIndex);
	}
}

void CustomizeEditorUI::BuildHitboxes(const AttackResourceCost* cost)
{
	// 打撃技の判定入力には配点設定と同じ範囲を使う。
	const auto* rules = edit.throwTechFrames ? nullptr : GetAttackEditorResourceRules();
	const float offsetMin = rules ? static_cast<float>(rules->offsetMin) : -1.0e6f;
	const float offsetMax = rules ? static_cast<float>(rules->offsetMax) : 1.0e6f;
	const float sizeMin = rules ? static_cast<float>(rules->sizeMin) : 0.0f;
	const float sizeMax = rules ? static_cast<float>(rules->sizeMax) : 100.0f;
	Section("攻撃判定");
	if (cost && rules)
	{
		AddResourceBadge(root, "resource/boxes", {panelWidth - 80, rowY - 32, panelWidth - 16, rowY - 6},
			cost->hitboxes, rules->areaBasePoints, std::abs(cost->hitboxes - rules->areaBasePoints) <= 2);
	}

	for (size_t i = 0; i < edit.attackData.hitboxes.size(); ++i)
	{
		const std::string id = "box/" + std::to_string(i);
		auto &box = edit.attackData.hitboxes[i];

		if (edit.attackData.hitboxes.size() > 1)
		{
			root.AddLabel(id, {12, rowY, panelWidth - 120, rowY + 28}, "判定 " + std::to_string(i + 1));
			root.AddButton(id + "/delete", {panelWidth - 96, rowY, panelWidth - 16, rowY + 28}, "削除");
			rowY += 32;
		}

		for (int axisRow = 0; axisRow < 2; ++axisRow)
		{
			const bool position = axisRow == 0;
			const int labelEnd = panelWidth * 24 / 100;
			const int middle = panelWidth * 60 / 100;
			root.AddNineSliceImage(id + "/row/" + std::to_string(axisRow), {20, rowY, labelEnd, rowY + 30},
								   GameUI::Theme::LabelBackgroundImage);
			root.AddLabel(id + "/label/" + std::to_string(axisRow), {24, rowY, labelEnd, rowY + 30},
						  position ? "位置" : "大きさ", true, 16);
			root.AddLabel(id + "/horizontal/" + std::to_string(axisRow),
						  {labelEnd + 12, rowY, labelEnd + 50, rowY + 30}, "横", true, 16);
			root.AddFloatInput(id + (position ? "/x" : "/w"), {labelEnd + 50, rowY, middle - 8, rowY + 30},
							   position ? box.offset.x : box.size.x, position ? offsetMin : sizeMin,
							   position ? offsetMax : sizeMax, .05f, 2, true, true);
			root.AddLabel(id + "/vertical/" + std::to_string(axisRow), {middle + 8, rowY, middle + 46, rowY + 30}, "縦",
						  true, 16);
			root.AddFloatInput(id + (position ? "/y" : "/h"), {middle + 46, rowY, panelWidth - 16, rowY + 30},
							   position ? box.offset.y : box.size.y, position ? offsetMin : sizeMin,
							   position ? offsetMax : sizeMax, .05f, 2, true, true);
			rowY += 34;
		}
	}

	root.AddButton("addBox", {12, rowY, panelWidth - 20, rowY + 30}, "＋ 攻撃判定を追加");
	rowY += 34;
}

void CustomizeEditorUI::BuildCancel(const AttackResourceCost* cost)
{
	Section("キャンセル設定");
	if (cost)
	{
		AddResourceBadge(root, "resource/cancel", {panelWidth - 80, rowY - 32, panelWidth - 16, rowY - 6},
			cost->cancel, 0, false);
	}

	const int half = panelWidth / 2;
	root.AddCheckbox("cancel", {12, rowY, half, rowY + 32}, "キャンセルを有効にする", edit.attackData.canAttackCancel);

	if (!edit.attackData.canAttackCancel)
	{
		rowY += 36;

		return;
	}

	const int total = std::max(1, GetAttackTotalFrames(edit.attackData.frame));
	const int endX = panelWidth * 74 / 100;
	root.AddLabel("cancelStart/label", {half - 4, rowY, half + 36, rowY + 32}, "開始", true, 16);
	root.AddIntegerInput("cancelStart", {half + 36, rowY, endX - 8, rowY + 32}, cancelStart, 1, total);
	root.AddLabel("cancelEnd/label", {endX - 4, rowY, endX + 36, rowY + 32}, "終了", true, 16);
	root.AddIntegerInput("cancelEnd", {endX + 36, rowY, panelWidth - 16, rowY + 32}, cancelEnd, 1, total);
	rowY += 36;

	const int column = (panelWidth - 24) / 3;
	root.AddCheckbox("normalCancel", {12, rowY, 12 + column, rowY + 30}, "通常技", normalCancel);
	root.AddCheckbox("specialCancel", {12 + column, rowY, 12 + column * 2, rowY + 30}, "必殺技", specialCancel);
	root.AddCheckbox("jumpCancel", {12 + column * 2, rowY, panelWidth - 12, rowY + 30}, "ジャンプ", jumpCancel);
	rowY += 34;
}

CustomizeAttackEditorAction CustomizeEditorUI::GetRequestedAction() const
{
	return requestedAction;
}

void CustomizeEditorUI::Update(CustomizeAttackEditorController &controller, CustomizePreviewController &preview,
							   int width, int height, std::string &status, CustomizeMotionEditorController &motion,
							   bool motionScreen, bool commonMotion, bool canUndo, bool canRedo)
{
	requestedAction = CustomizeAttackEditorAction::None;

	const bool canCommitTextForUndo = root.WantsTextInput();
	motionScreenActive = motionScreen;
	previewToolbarRects.clear();
	message = UserNotification(status);

	if (!motionScreen)
	{
		pastePanelOpen = false;
		mirrorPanelOpen = false;
	}

	const bool hadInlinePanel = presetPanelMode != 0 || pastePanelOpen || mirrorPanelOpen;
	multipleSelectionEnabled = motion.IsMultipleSelectionEnabled();
	motionName = motion.GetDisplayNameBuffer().data();

	// 数値・日本語入力中の取消は編集欄へ渡す。次の取消、または戻るボタンで画面を戻す。
	if (pendingPresetSave.valid() && pendingPresetSave.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
	{
		try
		{
			status = pendingPresetSave.get();
		}
		catch (const std::exception &)
		{
			status = "ポーズプリセットの保存に失敗しました。";
		}
	}

	const bool hadKeyboardCapture = root.WantsKeyboardCapture();
	auto input = suppressInputOnce ? GameUI::InputFrame{} : GameUI::UIInputSystem::GetFrame();
	if (!suppressInputOnce)
	{
		GameUI::UIInputSystem::AddKeyboardSubmit(input, root.WantsTextInput());
	}
	suppressInputOnce = false;
	timelineKeyMoved = false;

	edit = controller.GetEditState();

	auto &data = edit.attackData;
	heightIndex = IndexOf(Heights, data.attackHeight);
	reactionIndex = IndexOf(Reactions, data.hitReactionType);
	commandIndex = IndexOf(Commands, data.commandId);
	usableIndex = data.usableState == AttackUsableState::Air ? 1 : 0;
	cancelStart = data.cancelSetting.startFrame + 1;
	cancelEnd = data.cancelSetting.endFrame + 1;

	const auto &types = data.cancelSetting.cancelTypes;
	normalCancel = std::find(types.begin(), types.end(), AttackCancelType::Normal) != types.end();
	specialCancel = std::find(types.begin(), types.end(), AttackCancelType::Special) != types.end();
	jumpCancel = std::find(types.begin(), types.end(), AttackCancelType::Jump) != types.end();

	const bool hadCancel = data.canAttackCancel;

	const AttackEditorRegions regions = MakeRegions(width, height);
	const int split = regions.split;
	const int bottom = regions.timelineTop;
	panelWidth = width - split - 8;

	root.BeginFrame({0, 0, width, height}, input);

	const int headerHeight = std::max(44, height * 8 / 100);
	const bool commonThrow = edit.throwTechFrames.has_value();
	AddHeader(root, width, headerHeight, width * 28 / 100, commonThrow ? "共通投げの編集" : "技の編集");

	const int nameX = width * 28 / 100;
	root.AddLabel("header/name/label", {nameX, 8, nameX + 58, headerHeight - 10}, commonMotion ? "名前" : "技名", true,
				  20);
	root.AddTextInput("header/name", {nameX + 62, 10, width * 56 / 100, headerHeight - 12},
					  commonMotion ? motionName : data.displayName,
					  CustomizeAttackEditorController::AttackNameBufferSize - 1, true, true);

	if (!commonMotion)
	{
		root.AddLabel("header/category/label", {width * 58 / 100, 8, width * 62 / 100, headerHeight - 10}, "分類", true,
					  20);
		root.AddPanel({width * 63 / 100, 10, width * 75 / 100, headerHeight - 12}, GameUI::Theme::ButtonImage);
		root.AddLabel("header/category", {width * 63 / 100 + 10, 10, width * 75 / 100, headerHeight - 12},
					  commonThrow ? "投げ"
					  : controller.GetSelectedCategory() == CustomizeAttackCategory::Special ? "必殺技"
					  : controller.GetSelectedCategory() == CustomizeAttackCategory::Air   ? "空中技"
																						   : "地上技",
					  true, 20);
	}

	AddHistorySaveButtons(root, width, headerHeight, canUndo || canCommitTextForUndo, canRedo);

	root.AddPanel({split, headerHeight + 4, width - 8, bottom - 8}, GameUI::Theme::PanelImage);
	rowY = 0;

	const int actionTop = bottom - 64;

	if (motionScreen)
	{
		BuildMotionControls(motion, preview, commonMotion, headerHeight + 4, bottom - 8, split, width);

		const RECT toolbar = PreviewToolbar(width, height);
		const int x = toolbar.left, y = toolbar.top;
		previewToolbarRects.push_back(toolbar);
		root.AddPanel({x, y, toolbar.right, toolbar.bottom}, GameUI::Theme::PlaybackPanelImage);
		root.AddIconButton("gizmo/rotate", {x + 4, y + 4, x + 82, toolbar.bottom - 4}, "回転", "rotate", true, false,
						   !movementSelected && !preview.translationGizmoEnabled, 16);
		root.AddIconButton("gizmo/move", {x + 86, y + 4, x + 164, toolbar.bottom - 4}, "移動", "translate", true, false,
						   movementSelected || preview.translationGizmoEnabled, 16);
		root.AddCheckbox("selection/multiple", {x + 170, y + 4, x + 274, toolbar.bottom - 4}, "複数選択",
						 multipleSelectionEnabled, true, 16);
		root.AddCheckbox("preview/markers", {x + 280, y + 4, x + 382, toolbar.bottom - 4}, "マーカー",
						 showMarkers, true, 16);
		root.AddCheckbox("preview/ghost", {x + 388, y + 4, toolbar.right - 4, toolbar.bottom - 4}, "ゴースト",
						 showGhost, true, 16);

		if (multipleSelectionEnabled)
		{
			const RECT all{x + 100, toolbar.bottom + 6, x + 206, toolbar.bottom + 36};
			const RECT none{x + 212, toolbar.bottom + 6, x + 318, toolbar.bottom + 36};
			previewToolbarRects.push_back(all);
			previewToolbarRects.push_back(none);
			root.AddIconButton("select/all", {all.left, all.top, all.right, all.bottom}, "全選択", "select_all", true,
							   false, false, 16);
			root.AddIconButton("select/none", {none.left, none.top, none.right, none.bottom}, "全解除", "deselect_all",
							   true, false, false, 16);
		}
	}
	else
	{
		// 同じ下書きから全表示の消費を計算し、合計だけをスクロール領域の外に置く。
		std::optional<AttackResourceCost> resourceCost;
		int parameterTop = headerHeight + 12;
		if (const auto* rules = GetAttackEditorResourceRules(); !commonMotion && !edit.throwTechFrames && rules)
		{
			resourceCost = EvaluateAttackResource(*rules, data, edit.hitFrameAdvantage, edit.guardFrameAdvantage);
			BuildResourceSummary(*resourceCost, split + 12, parameterTop, width - 12);
			parameterTop += 66;
		}
		const auto* cost = resourceCost ? &*resourceCost : nullptr;
		root.BeginScrollArea("parameters",
							 {split + 8, parameterTop, width - 8, std::max(parameterTop + 1, actionTop - 34)},
							 contentHeight, scroll);
		BuildParameters(controller.GetSelectedCategory(), cost);
		if (edit.throwTechFrames)
		{
			BuildHitboxes(cost);
		}
		else
		{
			BuildBehavior(controller.GetSelectedCategory(), cost);
			BuildHitboxes(cost);
			BuildCancel(cost);
		}
		contentHeight = rowY + 16;

		root.EndScrollArea();
		root.AddIconButton("motion", {split + panelWidth / 5, actionTop, width - panelWidth / 5, bottom - 22},
						   "モーションを編集", "motion");
	}

	root.AddPanel({8, regions.previewBottom, split - 8, bottom - 8}, GameUI::Theme::PlaybackPanelImage);

	const int total = commonMotion ? std::max(1, motion.GetDraft().totalFrames) : GetAttackTotalFrames(data.frame);
	const int controlsY = regions.previewBottom + 10;
	const int controlsBottom = bottom - 18;
	const int buttonWidth = (split * 46 / 100 - 36) / 5;
	const char *buttonIds[] = {"play", "stop", "previous", "next"};
	const char *buttonImages[] = {"play", "pause", "previous", "next"};
	const char *buttonLabels[] = {"再生", "停止", "先頭へ", "末尾へ"};

	for (int i = 0; i < 4; ++i)
	{
		root.AddImageButton(
			buttonIds[i],
			{20 + i * (buttonWidth + 8), controlsY, 20 + i * (buttonWidth + 8) + buttonWidth, controlsBottom},
			buttonImages[i], buttonLabels[i], true, false);
	}

	const int frameX = split * 50 / 100;
	root.AddRule({frameX - 8, controlsY + 6, frameX - 7, controlsBottom - 6});
	root.AddLabel("frame", {frameX, controlsY, split * 73 / 100, controlsBottom},
				  "現在 " + std::to_string(preview.GetCurrentFrame()) + " / " + std::to_string(total) + " フレーム",
				  true, 18);
	root.AddIconButton("camera", {split * 74 / 100, controlsY, split - 20, controlsBottom}, "カメラリセット", "camera",
					   true, false);

	const GameUI::Rect timeline{8, bottom + 4, width - 8, height - 4};
	root.AddPanel(timeline, GameUI::Theme::PlaybackPanelImage);

	const int trackLeft = 138;
	const int trackRight = width - 40;
	const int trackWidth = std::max(1, trackRight - trackLeft);
	const auto timelineFrameX = [&](int frame)
	{
		return trackLeft + static_cast<int>(static_cast<long long>(trackWidth)
			* std::clamp(frame, 0, total) / std::max(1, total));
	};

	const int rulerY = bottom + (height - bottom) * 25 / 100;
	const int poseY = rulerY + 18;
	const int moveY = poseY + 36;
	const double fraction =
		static_cast<double>(std::clamp<long>(input.pointerPosition.x - trackLeft, 0, trackWidth)) / trackWidth;
	const int pointerFrame = static_cast<int>(fraction * total + 0.5);
	const int candidate = std::clamp(pointerFrame, 1, std::max(1, total)) - 1;

	if (input.focusLost)
	{
		timelineDragging = false;
		draggedKeyFrame = -1;
		keyDragStarted = false;
	}

	if (!input.focusLost && input.pointerPressed && timeline.Contains(input.pointerPosition))
	{
		int closest = 11;

		for (int lane = 0; lane < 2; ++lane)
		{
			const int y = lane == 0 ? poseY : moveY;

			if (std::abs(input.pointerPosition.y - y) > 10)
			{
				continue;
			}

			for (int frame = 0; frame < total; ++frame)
			{
				const auto distance = std::abs(input.pointerPosition.x - timelineFrameX(frame + 1));

				if (distance >= closest)
				{
					continue;
				}

				const bool hasKey = lane == 0 ? motion.HasMotionKeyframe(frame)
					: commonMotion ? motion.HasRootOffsetKeyframe(frame) : motion.HasAttackMovementKeyframe(data, frame);

				if (hasKey)
				{
					closest = static_cast<int>(distance);
					draggedKeyFrame = frame;
					draggedKeyLane = lane;
				}
			}
		}

		if (draggedKeyFrame >= 0)
		{
			keyPressX = input.pointerPosition.x;
			keyDragStarted = false;
			timelineDragging = false;
			preview.Stop();
		}
		else if (input.pointerPosition.x >= trackLeft)
		{
			timelineDragging = true;
			preview.Stop();
		}
	}

	if (draggedKeyFrame >= 0)
	{
		keyDragStarted = keyDragStarted || std::abs(input.pointerPosition.x - keyPressX) >= 3;

		if (input.pointerReleased)
		{
			const bool movement = draggedKeyLane == 1;
			timelineKeyMoved = keyDragStarted &&
				motion.MoveTimelineKey(data, commonMotion, movement, draggedKeyFrame, candidate, total);

			const int selectedFrame = timelineKeyMoved ? candidate : draggedKeyFrame;
			preview.SetCurrentFrame(selectedFrame + 1);
			movementSelected = movement;
			preview.CancelGizmoEditing();
			motion.EndIkEdit(preview);
			motion.RefreshFrameEditValues(selectedFrame);
		}

		if (input.pointerReleased || !input.pointerDown)
		{
			draggedKeyFrame = -1;
			keyDragStarted = false;
		}
	}

	if (timelineDragging)
	{
		preview.SetCurrentFrame(pointerFrame);

		if (input.pointerReleased || !input.pointerDown)
		{
			timelineDragging = false;
		}
	}

	const int trackHeight = std::max(24, (height - bottom) * 23 / 100);
	const int trackTop = height - trackHeight - 12;
	const int startupFrames = std::max(0, data.frame.startup - 1);
	const int activeFrames = std::max(0, data.frame.active);
	const int recoveryFrames = std::max(0, data.frame.recovery);

	// 0Fは攻撃前のためラベルを置かない。項目ごとの境界は目盛りと同じフレーム座標で求める。
	const int startupLeft = timelineFrameX(1);
	const int activeLeft = timelineFrameX(startupFrames + 1);
	// 持続は対象フレームの個数。8・9・10Fなら右端は10Fの目盛りに置く。
	const int activeLastFrame = activeFrames > 0 ? startupFrames + activeFrames : startupFrames + 1;
	const int recoveryLeft = timelineFrameX(activeLastFrame);
	const int startupWidth = activeLeft - startupLeft;
	const int activeWidth = activeFrames > 0 ? recoveryLeft - activeLeft : 0;
	const int recoveryWidth = recoveryFrames > 0 ? trackRight - recoveryLeft : 0;
	int phaseX = startupLeft;

	if (startupWidth > 0)
	{
		root.AddNineSliceImage("timeline/startup", {phaseX, trackTop, phaseX + startupWidth, trackTop + trackHeight},
							   "phase_startup");
		if (startupWidth > 70)
		{
			root.AddLabel("timeline/startup/label",
						  {phaseX + 4, trackTop + 2, phaseX + startupWidth - 2, trackTop + trackHeight - 2},
						  "前隙（" + std::to_string(startupFrames) + "F）", true, 19, true);
		}

		phaseX += startupWidth;
	}

	if (activeWidth > 0)
	{
		root.AddNineSliceImage("timeline/active", {phaseX, trackTop, phaseX + activeWidth, trackTop + trackHeight},
							   "phase_active");
		if (activeWidth > 90)
		{
			root.AddLabel("timeline/active/label",
						  {phaseX + 2, trackTop + 2, phaseX + activeWidth - 2, trackTop + trackHeight - 2},
						  "攻撃中（" + std::to_string(activeFrames) + "F）", true, 19, true);
		}

		phaseX += activeWidth;
	}

	if (recoveryWidth > 0)
	{
		root.AddNineSliceImage("timeline/recovery", {phaseX, trackTop, trackRight, trackTop + trackHeight},
							   "phase_recovery");
		if (recoveryWidth > 70)
		{
			root.AddLabel("timeline/recovery/label",
						  {phaseX + 2, trackTop + 2, trackRight - 2, trackTop + trackHeight - 2},
						  "後隙（" + std::to_string(recoveryFrames) + "F）", true, 19, true);
		}
	}

	const int divisions = std::max(1, total);
	const int labelStep = total >= TimelineSparseLabelThreshold ? 5 : 1;
	const int playheadX = timelineFrameX(preview.GetCurrentFrame());
	root.AddRule({trackLeft, rulerY, trackRight, rulerY + 1});

	const auto trackLabel = [&](const char *id, const char *label, const char *image, int y)
	{
		root.AddPanel({18, y - 15, 126, y + 15}, GameUI::Theme::ButtonImage);
		root.AddImage(std::string(id) + "/icon", {26, y - 10, 46, y + 10}, image);
		root.AddLabel(id, {50, y - 14, 122, y + 14}, label, true, 16, true, true);
	};
	trackLabel("timeline/pose", "ポーズ", "motion", poseY);
	trackLabel("timeline/movement", "移動", "translate", moveY);
	root.AddRule({trackLeft, poseY, trackRight, poseY + 3});
	root.AddRule({trackLeft, moveY, trackRight, moveY + 3});
	// 表示フレームは内部キー+1。0は待機姿勢なのでキーを表示しない。
	for (int frame = 0; frame < total; ++frame)
	{
		const bool pose = motion.HasMotionKeyframe(frame);
		const bool move =
			commonMotion ? motion.HasRootOffsetKeyframe(frame) : motion.HasAttackMovementKeyframe(data, frame);
		for (int lane = 0; lane < 2; ++lane)
		{
			if (lane == 0 ? !pose : !move)
			{
				continue;
			}

			const int y = lane == 0 ? poseY : moveY;
			const bool moving = keyDragStarted && frame == draggedKeyFrame && lane == draggedKeyLane;
			const int x = timelineFrameX((moving ? candidate : frame) + 1);
			root.AddImage("key/" + std::to_string(lane) + "/" + std::to_string(frame),
						  {x - 9, y - 9, x + 9, y + 9}, lane == 0 ? "keyframe" : "keyframe_movement");
		}
	}

	for (int i = 0; i <= divisions; ++i)
	{
		const int frame = total * i / divisions;
		const int x = timelineFrameX(frame);
		root.AddRule({x, rulerY - 10, x + 1, rulerY});
		// 現在位置の数字は緑の目印内に一度だけ描く。近接する目盛り文字も重ねない。
		const bool endpoint = frame == 0 || frame == total;
		const bool nearLastLabel = frame != total && total - frame < labelStep;

		if ((endpoint || (frame % labelStep == 0 && !nearLastLabel)) && std::abs(x - playheadX) >= 28)
		{
			root.AddLabel("timeline/tick/" + std::to_string(i), {x - 22, rulerY - 38, x + 22, rulerY - 14},
						  std::to_string(frame), true, 15, true);
		}
	}

	root.AddRule({playheadX, rulerY - 24, playheadX + 2, trackTop});
	root.AddImage("timeline/playhead", {playheadX - 20, rulerY - 39, playheadX + 20, rulerY - 9}, "playhead");
	root.AddLabel("timeline/playhead/value", {playheadX - 20, rulerY - 38, playheadX + 20, rulerY - 14},
				  std::to_string(preview.GetCurrentFrame()), true, 15, true);
	if (!motionScreen)
	{
		root.AddLabel("status", {split + 24, bottom - 92, width - 24, bottom - 66}, message, true, 13);
	}

	root.EndFrame();

	// UIの選択番号は保存しない。既存Controllerと同じ列挙値・内部0始まりへ戻す。
	data.attackHeight = Heights[heightIndex];
	data.usableState = usableIndex == 1 ? AttackUsableState::Air : AttackUsableState::Ground;
	data.hitReactionType = Reactions[reactionIndex];
	data.commandId = Commands[commandIndex];

	if (hadCancel)
	{
		data.cancelSetting.startFrame = cancelStart - 1;
		data.cancelSetting.endFrame = std::max(cancelStart, cancelEnd) - 1;
		data.cancelSetting.cancelTypes.clear();

		if (normalCancel)
		{
			data.cancelSetting.cancelTypes.push_back(AttackCancelType::Normal);
		}

		if (specialCancel)
		{
			data.cancelSetting.cancelTypes.push_back(AttackCancelType::Special);
		}

		if (jumpCancel)
		{
			data.cancelSetting.cancelTypes.push_back(AttackCancelType::Jump);
		}
	}

	if (!hadCancel && data.canAttackCancel && data.cancelSetting.startFrame == 0 && data.cancelSetting.endFrame == 0 &&
		data.cancelSetting.cancelTypes.empty())
	{
		data.cancelSetting.startFrame = GetAttackActiveEndFrameExclusive(data.frame);
		data.cancelSetting.endFrame = std::max(data.cancelSetting.startFrame, GetAttackTotalFrames(data.frame) - 1);
		data.cancelSetting.cancelTypes.push_back(AttackCancelType::Special);
	}

	// 部品はDrawまでスナップショットを参照する。配列の追加削除は別コピーへ適用して参照切れを防ぐ。
	auto result = edit;

	for (size_t i = 0; i < data.hitboxes.size(); ++i)
	{
		if (root.WasActivated("box/" + std::to_string(i) + "/delete") && result.attackData.hitboxes.size() > 1)
		{
			result.attackData.hitboxes.erase(result.attackData.hitboxes.begin() + static_cast<std::ptrdiff_t>(i));
			break;
		}
	}

	if (root.WasActivated("addBox"))
	{
		AttackHitboxData box;
		box.offset = {2.5f, 4.0f};
		box.size = {2.0f, 2.0f};
		result.attackData.hitboxes.push_back(box);
	}

	if (motionScreen)
	{
		edit = result;
		ApplyMotionControls(motion, preview, commonMotion, status,
							{regions.preview.left, regions.preview.top, regions.preview.right, regions.preview.bottom});
		result = edit;
	}

	if (!commonMotion)
	{
		controller.ApplyEditState(result);
	}

	const int updatedTotal =
		commonMotion ? std::max(1, motion.GetDraft().totalFrames) : GetAttackTotalFrames(controller.GetDraft().frame);
	if (!commonMotion && motion.HasDraft())
	{
		motion.GetDraft().totalFrames = updatedTotal;
		motion.GetDraft().looping = false;
	}

	preview.ClampCurrentFrame(updatedTotal);

	if (root.WasActivated("play"))
	{
		preview.Play(updatedTotal);
	}

	if (root.WasActivated("stop"))
	{
		preview.Stop();
	}

	if (root.WasActivated("previous"))
	{
		preview.Stop();
		preview.SetCurrentFrame(0);
	}

	if (root.WasActivated("next"))
	{
		preview.Stop();
		preview.SetCurrentFrame(updatedTotal);
	}

	if (root.WasActivated("camera"))
	{
		preview.ResetCamera();
	}

	if (root.WasActivated("save"))
	{
		requestedAction = CustomizeAttackEditorAction::Save;

		return;
	}

	if (hadInlinePanel && !input.composing &&
		(input.cancelPressed || input.keysPressed[static_cast<size_t>(GameUI::Key::Escape)]))
	{
		presetPanelMode = 0;
		pastePanelOpen = false;
		mirrorPanelOpen = false;
	}

	if (root.WasActivated("undo"))
	{
		requestedAction = CustomizeAttackEditorAction::Undo;

		return;
	}

	if (root.WasActivated("redo"))
	{
		requestedAction = CustomizeAttackEditorAction::Redo;

		return;
	}

	if (root.WasActivated("motion"))
	{
		requestedAction = motionScreen ? (commonMotion ? CustomizeAttackEditorAction::Back
													   : CustomizeAttackEditorAction::OpenAttackEditor)
									   : controller.RequestOpenMotionEditor();
		return;
	}

	if (root.WasActivated("back"))
	{
		requestedAction = controller.RequestBack();

		return;
	}

	if (!hadInlinePanel && !pastePanelOpen && !mirrorPanelOpen && presetPanelMode == 0
		&& !hadKeyboardCapture && !input.composing &&
		(input.cancelPressed || input.keysPressed[static_cast<size_t>(GameUI::Key::Escape)]))
	{
		requestedAction = controller.RequestBack();
	}
}

void CustomizeEditorUI::Draw(Renderer &renderer) const
{
	root.Draw(renderer);
}

void CustomizeEditorUI::AddHeader(GameUI::Root &root, int width, int height, int titleRight,
	std::string_view title, float titleSize)
{
	root.AddPanel({0, 0, width, height}, GameUI::Theme::HeaderImage);
	root.AddIconButton("back", {16, 8, 82, height - 10}, "", "back");
	root.AddImage("title/accent", {94, 0, 128, height}, GameUI::Theme::HeaderAccentImage);
	root.AddLabel("title", {136, 6, titleRight, height - 6}, title, true, titleSize, false, true);
}

void CustomizeEditorUI::AddHistorySaveButtons(GameUI::Root &root, int width, int height,
	bool canUndo, bool canRedo, bool canSave)
{
	root.AddIconButton("undo", {width * 78 / 100, 8, width * 83 / 100, height - 10}, "", "undo", canUndo, false);
	root.AddIconButton("redo", {width * 84 / 100, 8, width * 89 / 100 - 8, height - 10}, "", "redo", canRedo, false);
	root.AddPrimaryButton("save", {width * 89 / 100, 8, width - 16, height - 10}, "保存", canSave);
}

void CustomizeEditorUI::ResetAfterHistory()
{
	root = GameUI::Root{};
	presetPanelMode = 0;
	pastePanelOpen = false;
	mirrorPanelOpen = false;
	timelineDragging = false;
	draggedKeyFrame = -1;
	keyDragStarted = false;
	timelineKeyMoved = false;
	suppressInputOnce = true;
	// スクロール・マーカー表示・編集トラックは利用者の操作状態として維持する。
}
