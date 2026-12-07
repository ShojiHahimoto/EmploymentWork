#include "System/PlayerInvincibilitySystem.h"

#include "Component/StateComponent.h"
#include "Core/GameObject.h"
#include "Core/World.h"

void PlayerInvincibilitySystem::Update(World& world)
{
	// プレイヤーのうち、行動状態を取得できる対象だけを更新する。
	for (GameObject& object : world.GetGameObjects())
	{
		if (object.tag != GameObjectTag::Player)
		{
			continue;
		}

		StateComponent* state = world.GetComponent<StateComponent>(object.id);
		if (!state)
		{
			continue;
		}

		// 現在の行動と接地状態から無敵フラグを更新する。
		state->isInvincible = IsInvincibleByState(*state);
	}
}

bool PlayerInvincibilitySystem::IsInvincibleByState(const StateComponent& state)
{
	// ダウン中と起き上がり中は無敵にする。
	if (state.currentActionState == PlayerActionState::Down
		|| state.currentActionState == PlayerActionState::WakeUp)
	{
		return true;
	}

	// AirHitstun が着地した直後、Down に遷移するまでの同一フレームだけ追撃を受けないようにする。
	return state.currentActionState == PlayerActionState::AirHitstun && state.isGrounded;
}
