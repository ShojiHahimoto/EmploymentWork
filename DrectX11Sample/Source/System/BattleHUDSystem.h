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
	static void Update(World& world, int screenWidth, int screenHeight, bool holdDamage = true);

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
		"assets/texture/UI/Parts/Battle/Round_Won.png"
	};
	using Textures = std::array<ID3D11ShaderResourceView*, TexturePaths.size()>;
	static void Draw(Renderer& renderer, const World& world, int screenWidth, int screenHeight,
		ID3D11ShaderResourceView* numberTexture, const Textures& textures, const std::array<int, 2>& roundPoints,
		bool isBattle, const BattleSetup::BattleSetupData& setup);
	static void DrawResultMenu(Renderer& renderer, int width, int height,
		const BattleSetup::BattleSetupData& setup, const BattleResultMenu& menu);
	static void DrawPauseMenu(Renderer& renderer, int width, int height, bool isBattle, int selectedIndex);

private:
	static void UpdateUIObject(World& world, GameObject& object, int screenWidth, bool holdDamage);
	static void UpdateHealthGauge(World& world, GameObject& object, HealthGaugeComponent& gauge, int screenWidth,
		bool holdDamage);

};
