#pragma once

#include "Data/AttackData.h"

#include <array>
#include <optional>
#include <string>

struct AttackResourceRule
{
	// 基準の入力値と、その値で消費するポイント。
	int baseValue{};
	int basePoints{};
	// ポイントが変わる入力値の間隔。
	int step{};
	// 基準から下げる側、上げる側の1区切りあたりの増減。
	int below{};
	int above{};
	// 確定済みの入力下限と上限。未確定なら空。
	std::optional<int> min;
	std::optional<int> max;
};

struct AttackResourceRules
{
	// 通常技と必殺技それぞれのダメージ配点。
	AttackResourceRule normalDamage, specialDamage;
	// 発生、持続、硬直の配点。
	AttackResourceRule startup, active, recovery;
	// ヒット時とガード時の硬直差の配点。
	AttackResourceRule hitAdvantage, guardAdvantage;
	// コマンド加算前の上限。
	int baseLimit{};
	// ガード後の硬直差が+1F以上の区間での1Fあたりの追加点。
	int guardPositivePoints{};
	// 攻撃判定の基準面積。
	double baseArea{};
	// 基準面積の消費ポイント。
	int areaBasePoints{};
	// 判定の位置と寸法の入力範囲。
	int offsetMin{}, offsetMax{}, sizeMin{}, sizeMax{};
	// キャンセルを許可したときの消費ポイント。
	int specialCancelPoints{}, jumpCancelPoints{};
	// 波動から一回転までのコマンド別上限加算。
	std::array<int, 6> commandBonuses{};
};

struct AttackResourceCost
{
	// 各設定項目の消費ポイント。
	int damage{}, startup{}, active{}, recovery{};
	int hitAdvantage{}, guardAdvantage{}, hitboxes{}, specialCancel{}, jumpCancel{};
	// 消費合計とコマンド加算後の上限。
	int used{}, limit{};
};

/// <summary>エディター専用の配点設定を読み込む。</summary>
/// <param name="path">配点JSONのパス。</param>
/// <param name="rules">成功時の読み込み結果。</param>
/// <param name="error">失敗時の理由。</param>
/// <returns>設定を読み込めた場合はtrue。</returns>
bool LoadAttackResourceRules(const std::string& path, AttackResourceRules& rules, std::string& error);

/// <summary>編集中の技の項目別消費と上限を計算する。</summary>
/// <param name="rules">読み込み済みの配点設定。</param>
/// <param name="attack">編集中の技。</param>
/// <param name="hitAdvantage">画面上のヒット硬直差。</param>
/// <param name="guardAdvantage">画面上のガード硬直差。</param>
/// <returns>項目別消費、合計、上限。</returns>
AttackResourceCost EvaluateAttackResource(const AttackResourceRules& rules, const AttackData& attack,
	int hitAdvantage, int guardAdvantage);

/// <summary>入力と保存で共有する設定を取得する。読込失敗時はnullptr。</summary>
const AttackResourceRules* GetAttackEditorResourceRules();

/// <summary>技の入力値が設定範囲と保存可能な硬直差に収まるかを確認する。</summary>
/// <param name="rules">配点と入力範囲の設定。</param>
/// <param name="attack">編集中の技。</param>
/// <param name="hitAdvantage">ヒット硬直差。</param>
/// <param name="guardAdvantage">ガード硬直差。</param>
/// <returns>入力をそのまま保存できる場合はtrue。</returns>
bool IsAttackResourceInputValid(const AttackResourceRules& rules, const AttackData& attack,
	int hitAdvantage, int guardAdvantage);
