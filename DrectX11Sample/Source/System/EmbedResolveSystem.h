#pragma once

class World;

class EmbedResolveSystem
{
public:
	static constexpr float StageMinX = -45.0f;
	static constexpr float StageMaxX = 45.0f;

	static void Update(World& world, bool resolveLegacyGround = true);
	static void ResolvePoseGround(World& world, bool applyVisual = true);
	static void ResolveTemporaryGround(World& world);
	static void PlacePlayersAtWall(World& world, bool rightWall, int leftSide = 0);

private:
	static void ResolveWallBounds(World& world);
	static void ResolveCameraViewBounds(World& world);
	static void ResolvePlayerPushBoxes(World& world);
};
