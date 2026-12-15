#include "Customize/AttackResourceRules.h"
#include "Data/JsonValue.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>

namespace
{
	/// <summary>整数設定を取得する。値がない場合や整数でない場合は空を返す。</summary>
	std::optional<int> ReadInt(const JsonValue& object, const char* key)
	{
		const auto* value = object.Find(key);
		if (!value || !value->IsNumber())
		{
			return {};
		}

		const double number = value->AsNumber();
		if (!std::isfinite(number) || std::trunc(number) != number || std::abs(number) > 1000000)
		{
			return {};
		}
		return static_cast<int>(number);
	}

	/// <summary>個別項目の区切り、配点、入力範囲を読み込む。</summary>
	bool ReadRule(const JsonValue& object, AttackResourceRule& rule)
	{
		const auto baseValue = ReadInt(object, "baseValue");
		const auto basePoints = ReadInt(object, "basePoints");
		const auto step = ReadInt(object, "step");
		const auto below = ReadInt(object, "below");
		const auto above = ReadInt(object, "above");
		const auto min = ReadInt(object, "min");
		const auto max = ReadInt(object, "max");

		// 必須値と、指定された範囲の整合性を検査する。
		if (!baseValue || !basePoints || *basePoints < 0 || !step || *step <= 0 || !below || !above
			|| (object.Find("min") && !min) || (object.Find("max") && !max)
			|| (min && *min > *baseValue) || (max && *max < *baseValue))
		{
			return false;
		}
		rule = {*baseValue, *basePoints, *step, *below, *above, min, max};
		return true;
	}

	/// <summary>基準値からの区切りに応じた消費を計算する。</summary>
	int Cost(const AttackResourceRule& rule, int value)
	{
		const int delta = value - rule.baseValue;
		// 基準を含む区間は上側に伸ばす。例: 基準100、幅100なら100〜199が同額。
		const int steps = delta < 0 ? 1 + (-delta - 1) / rule.step : delta / rule.step;
		return std::max(0, rule.basePoints + steps * (delta < 0 ? rule.below : rule.above));
	}
}

bool LoadAttackResourceRules(const std::string& path, AttackResourceRules& rules, std::string& error)
{
	// JSONを読み込み、BOMを外して共通パーサーへ渡す。
	std::ifstream file(path, std::ios::binary);
	if (!file)
	{
		error = path + ": cannot open resource rules";
		return false;
	}
	std::string text(std::istreambuf_iterator<char>{file}, {});
	if (text.starts_with("\xEF\xBB\xBF"))
	{
		text.erase(0, 3);
	}
	JsonValue root;
	if (!JsonParser::Parse(text, root, error))
	{
		return false;
	}

	// 全項目の読み込みに成功するまで、呼び出し元の設定は変更しない。
	AttackResourceRules loaded;
	const auto* parameters = root.Find("parameters");
	const auto* commands = root.Find("commands");
	const auto baseLimit = ReadInt(root, "baseLimit");
	const auto* guard = parameters ? parameters->Find("guardAdvantage") : nullptr;
	const auto guardPositive = guard ? ReadInt(*guard, "aboveZero") : std::nullopt;
	const auto* cancel = root.Find("cancel");
	const auto specialCancel = cancel ? ReadInt(*cancel, "special") : std::nullopt;
	const auto jumpCancel = cancel ? ReadInt(*cancel, "jump") : std::nullopt;
	const auto* boxes = root.Find("hitboxes");
	const auto* area = boxes ? boxes->Find("baseArea") : nullptr;
	if (!parameters || !commands || !baseLimit || *baseLimit <= 0 || !guardPositive || *guardPositive < 0
		|| !specialCancel || *specialCancel < 0 || !jumpCancel || *jumpCancel < 0 || !area || !area->IsNumber() || !std::isfinite(area->AsNumber()) || area->AsNumber() <= 0)
	{
		error = path + ": invalid resource settings";
		return false;
	}
	loaded.baseLimit = *baseLimit;
	loaded.guardPositivePoints = *guardPositive;
	loaded.specialCancelPoints = *specialCancel;
	loaded.jumpCancelPoints = *jumpCancel;
	// 判定の基準面積と編集範囲を取得する。
	loaded.baseArea = area->AsNumber();
	const auto points = ReadInt(*boxes, "basePoints");
	const auto offsetMin = ReadInt(*boxes, "offsetMin");
	const auto offsetMax = ReadInt(*boxes, "offsetMax");
	const auto sizeMin = ReadInt(*boxes, "sizeMin");
	const auto sizeMax = ReadInt(*boxes, "sizeMax");
	if (!points || *points < 0 || !offsetMin || !offsetMax || *offsetMin > *offsetMax
		|| !sizeMin || !sizeMax || *sizeMin < 0 || *sizeMin > *sizeMax)
	{
		error = path + ": invalid hitbox settings";
		return false;
	}
	loaded.areaBasePoints = *points;
	loaded.offsetMin = *offsetMin;
	loaded.offsetMax = *offsetMax;
	loaded.sizeMin = *sizeMin;
	loaded.sizeMax = *sizeMax;

	if (const auto* value = parameters->Find("normalDamage"); !value || !ReadRule(*value, loaded.normalDamage))
	{
		error = path + ": invalid normalDamage";
		return false;
	}
	if (const auto* value = parameters->Find("specialDamage"); !value || !ReadRule(*value, loaded.specialDamage))
	{
		error = path + ": invalid specialDamage";
		return false;
	}
	if (const auto* value = parameters->Find("startup"); !value || !ReadRule(*value, loaded.startup))
	{
		error = path + ": invalid startup";
		return false;
	}
	if (const auto* value = parameters->Find("active"); !value || !ReadRule(*value, loaded.active))
	{
		error = path + ": invalid active";
		return false;
	}
	if (const auto* value = parameters->Find("recovery"); !value || !ReadRule(*value, loaded.recovery))
	{
		error = path + ": invalid recovery";
		return false;
	}
	if (const auto* value = parameters->Find("hitAdvantage"); !value || !ReadRule(*value, loaded.hitAdvantage))
	{
		error = path + ": invalid hitAdvantage";
		return false;
	}
	if (const auto* value = parameters->Find("guardAdvantage"); !value || !ReadRule(*value, loaded.guardAdvantage))
	{
		error = path + ": invalid guardAdvantage";
		return false;
	}
	// コマンド加算を、列挙値に対応する順序で格納する。
	constexpr const char* names[] = {"Hadouken", "Tatsumaki", "Shoryuu", "Yoga", "ReverseYoga", "FullRotate"};
	for (size_t index = 0; index < loaded.commandBonuses.size(); ++index)
	{
		const auto bonus = ReadInt(*commands, names[index]);
		if (!bonus || *bonus < 0)
		{
			error = path + ": invalid command bonus: " + names[index];
			return false;
		}
		loaded.commandBonuses[index] = *bonus;
	}

	rules = loaded;
	error.clear();
	return true;
}

AttackResourceCost EvaluateAttackResource(const AttackResourceRules& rules, const AttackData& attack,
	int hitAdvantage, int guardAdvantage)
{
	// 技種別に応じたダメージ基準と、入力欄に表示している硬直差から計算する。
	const bool special = attack.attackKind == AttackKind::Special;
	AttackResourceCost result;
	result.damage = Cost(special ? rules.specialDamage : rules.normalDamage, attack.damage);
	result.startup = Cost(rules.startup, attack.frame.startup);
	result.active = Cost(rules.active, attack.frame.active);
	result.recovery = Cost(rules.recovery, attack.frame.recovery);
	result.hitAdvantage = Cost(rules.hitAdvantage, hitAdvantage);
	result.guardAdvantage = Cost(rules.guardAdvantage, std::min(0, guardAdvantage))
		+ std::max(0, guardAdvantage) * rules.guardPositivePoints;

	// 有効な矩形の面積を合計してから、消費ポイントへ切り上げる。
	double area = 0.0;
	for (const auto& hitbox : attack.hitboxes)
	{
		if (hitbox.size.x > 0 && hitbox.size.y > 0)
		{
			area += static_cast<double>(hitbox.size.x) * hitbox.size.y;
		}
	}
	result.hitboxes = static_cast<int>(std::ceil(area * rules.areaBasePoints / rules.baseArea));
	// 有効なキャンセル種別の消費をそれぞれ加える。
	if (attack.canAttackCancel)
	{
		const auto& types = attack.cancelSetting.cancelTypes;
		result.specialCancel = std::find(types.begin(), types.end(), AttackCancelType::Special) != types.end()
			? rules.specialCancelPoints : 0;
		result.jumpCancel = std::find(types.begin(), types.end(), AttackCancelType::Jump) != types.end()
			? rules.jumpCancelPoints : 0;
	}
	result.used = result.damage + result.startup + result.active + result.recovery
		+ result.hitAdvantage + result.guardAdvantage + result.hitboxes + result.specialCancel + result.jumpCancel;

	// 必殺技のコマンドは、消費量を変えずに上限を増やす。
	const int command = static_cast<int>(attack.commandId) - static_cast<int>(AttackCommandId::Hadouken);
	result.limit = rules.baseLimit;
	if (special && command >= 0 && command < static_cast<int>(rules.commandBonuses.size()))
	{
		result.limit += rules.commandBonuses[command];
	}

	return result;
}

const AttackResourceRules* GetAttackEditorResourceRules()
{
	// 入力欄と保存検査で同じ設定を共有する。
	static const auto rules = []() -> std::optional<AttackResourceRules>
	{
		AttackResourceRules loaded;
		std::string error;
		if (!LoadAttackResourceRules("assets/Settings/AttackResourceRules.json", loaded, error))
		{
			return std::nullopt;
		}
		return loaded;
	}();
	return rules ? &*rules : nullptr;
}

bool IsAttackResourceInputValid(const AttackResourceRules& rules, const AttackData& attack,
	int hitAdvantage, int guardAdvantage)
{
	// 設定範囲と、スタンが負にならない硬直差の下限を確認する。
	const auto within = [](int value, const AttackResourceRule& rule)
	{
		return (!rule.min || value >= *rule.min) && (!rule.max || value <= *rule.max);
	};
	const auto& damage = attack.attackKind == AttackKind::Special ? rules.specialDamage : rules.normalDamage;
	const int minimumAdvantage = -GetAttackerRemainingFramesOnFirstActiveHit(attack.frame);
	if (!within(attack.damage, damage) || !within(attack.frame.startup, rules.startup)
		|| !within(attack.frame.active, rules.active) || !within(attack.frame.recovery, rules.recovery)
		|| !within(hitAdvantage, rules.hitAdvantage) || !within(guardAdvantage, rules.guardAdvantage)
		|| hitAdvantage < minimumAdvantage || guardAdvantage < minimumAdvantage)
	{
		return false;
	}

	// 判定の位置と大きさを両軸で確認する。
	return std::all_of(attack.hitboxes.begin(), attack.hitboxes.end(), [&rules](const auto& box)
	{
		return box.offset.x >= rules.offsetMin && box.offset.x <= rules.offsetMax
			&& box.offset.y >= rules.offsetMin && box.offset.y <= rules.offsetMax
			&& box.size.x >= rules.sizeMin && box.size.x <= rules.sizeMax
			&& box.size.y >= rules.sizeMin && box.size.y <= rules.sizeMax;
	});
}
