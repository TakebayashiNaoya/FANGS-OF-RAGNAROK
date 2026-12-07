/**
 * @file Wolf.h
 * @brief 狼のキャラクター
 */
#pragma once
#include <cstdint>
#include <memory>
#include "Character.h"


namespace game
{
	/**
	 * @brief 狼のキャラクター
	 * @details プレイヤーの狼も敵の狼もこのクラスで作り、渡すControllerだけを替える。
	 */
	class Wolf : public Character
	{
	public:
		Wolf(std::unique_ptr<ICharacterController> controller, std::uint8_t layer);
	};
} // namespace game
