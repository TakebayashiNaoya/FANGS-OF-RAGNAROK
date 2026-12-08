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
	 */
	class Wolf : public Character
	{
	public:
		Wolf(std::unique_ptr<ICharacterController> controller, std::uint8_t collisionLayer);
	};
} // namespace game
