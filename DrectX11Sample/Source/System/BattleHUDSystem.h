#pragma once

#include <array>
#include <d3d11.h>

struct BattleTimerComponent;
struct GameObject;
struct HealthGaugeComponent;
struct TransformComponent;
class World;
class Renderer;
struct BattleResultMenu;
namespace BattleSetup
{
	struct BattleSetupData;
}

class BattleHUDSystem
{
public:
	/// <summary>UIタグを持つ GameObject を走査し、HUD用 Component ごとの表示状態を更新する。</summary>
	/// <param name="world">HUD GameObject と Player の HealthComponent を保持する World。</param>
	/// <param name="screenWidth">現在の描画幅。</param>
	/// <param name="screenHeight">現在の描画高さ。</param>
	/// <param name="holdDamage">被弾状態に応じてダメージ表示を保持する場合は true。</param>
	static void Update(World& world, int screenWidth, int screenHeight, bool holdDamage = true);

	// 読み込み側と描画側で共有するHUD素材の順序。
	static constexpr std::array TexturePaths{
		"assets/texture/UI/Parts/Battle/HPBar_Frame.png",
		"assets/texture/UI/Parts/Battle/HPBar_Red.png",
		"assets/texture/UI/Parts/Battle/HPBar_Blue.png",
		"assets/texture/UI/Parts/Battle/HPBar_Yellow.png",
		"assets/texture/UI/Parts/Battle/PlayerPlate_P1.png",
		"assets/texture/UI/Parts/Battle/Icon_Player1.png",
		"assets/texture/UI/Parts/Battle/Icon_Player2.png",
		"assets/texture/UI/Parts/Battle/Round_Empty.png",
		"assets/texture/UI/Parts/Battle/Timer_Digits.png",
		"assets/texture/UI/Parts/SlotSelect/badge_a.png",
		"assets/texture/UI/Parts/SlotSelect/badge_b.png",
		"assets/texture/UI/Parts/SlotSelect/badge_x.png",
		"assets/texture/UI/Parts/SlotSelect/badge_y.png",
		"assets/texture/UI/Parts/Battle/PlayerPlate_P2.png",
		"assets/texture/UI/Parts/Battle/Round_Won.png",
		"assets/texture/UI/Parts/Battle/Combo_Digits.png"
	};
	using Textures = std::array<ID3D11ShaderResourceView*, TexturePaths.size()>;
	/// <summary>HPバーとプレイヤー表示を描き、モード別にタイマー・取得ラウンドか入力履歴を表示する。</summary>
	/// <param name="renderer">ラベルを合成する描画先。</param>
	/// <param name="world">HP表示、タイマー、入力履歴を参照するWorld。</param>
	/// <param name="screenWidth">描画領域の幅。</param>
	/// <param name="screenHeight">描画領域の高さ。</param>
	/// <param name="numberTexture">入力履歴の数字に使うテクスチャ。</param>
	/// <param name="textures">TexturePathsと同じ順序のHUD素材。</param>
	/// <param name="roundPoints">1P、2Pの順の取得ラウンド数。</param>
	/// <param name="isBattle">通常対戦ならtrue、トレーニングならfalse。</param>
	/// <param name="showCombos">コンボ表示を合成する場合はtrue。</param>
	/// <param name="setup">入力履歴を表示する人間側の判定に使う対戦設定。</param>
	static void Draw(Renderer& renderer, const World& world, int screenWidth, int screenHeight,
		ID3D11ShaderResourceView* numberTexture, const Textures& textures, const std::array<int, 2>& roundPoints,
		bool isBattle, bool showCombos, const BattleSetup::BattleSetupData& setup);
	/// <summary>人間側のリザルト選択肢とフォーカス、決定済み表示を描画する。</summary>
	/// <param name="renderer">専用UIの合成先。</param>
	/// <param name="width">描画幅。</param>
	/// <param name="height">描画高さ。</param>
	/// <param name="setup">メニューを表示する側を決める対戦設定。</param>
	/// <param name="menu">各側の選択状態。</param>
	static void DrawResultMenu(Renderer& renderer, int width, int height,
		const BattleSetup::BattleSetupData& setup, const BattleResultMenu& menu);
	/// <summary>ポーズの4項目と現在の選択を画面中央に描画する。</summary>
	/// <param name="renderer">描画先のレンダラー。</param>
	/// <param name="width">画面幅。</param>
	/// <param name="height">画面高さ。</param>
	/// <param name="isBattle">通常対戦ならtrue。</param>
	/// <param name="selectedIndex">選択中の項目番号。</param>
	static void DrawPauseMenu(Renderer& renderer, int width, int height, bool isBattle, int selectedIndex);

private:
	/// <summary>
	/// UIタグを持つ 1 つの GameObject に対して、保持 Component に応じた更新処理を呼ぶ。
	/// </summary>
	/// <param name="world">Component を取得する World。</param>
	/// <param name="object">更新対象の UI GameObject。</param>
	/// <param name="screenWidth">現在の描画幅。</param>
	/// <param name="holdDamage">ダメージ表示の保持を許可する場合は true。</param>
	static void UpdateUIObject(World& world, GameObject& object, int screenWidth, bool holdDamage);
	/// <summary>
	/// HealthGaugeComponent の表示割合と画面上の配置を更新する。
	/// </summary>
	/// <param name="world">Player の HealthComponent と StateComponent を保持する World。</param>
	/// <param name="object">HealthGaugeComponent を持つ UI GameObject。</param>
	/// <param name="gauge">更新する HealthGaugeComponent。</param>
	/// <param name="screenWidth">現在の描画幅。</param>
	/// <param name="holdDamage">false の場合、被弾状態に関係なくダメージ表示を現在HPに揃える。</param>
	static void UpdateHealthGauge(World& world, GameObject& object, HealthGaugeComponent& gauge, int screenWidth,
		bool holdDamage);

};
