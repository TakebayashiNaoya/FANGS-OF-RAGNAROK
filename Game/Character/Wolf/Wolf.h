/**
 * @file Wolf.h
 * @brief 狼のキャラクター
 */
#pragma once
#include <cstdint>
#include <memory>
#include "Character/Character.h"


namespace game
{
	/**
	 * @brief 狼のキャラクター
	 */
	class Wolf : public Character
	{
	public:
		Wolf(std::unique_ptr<ICharacterController> controller, std::uint8_t collisionLayer);


	protected:
		std::unique_ptr<CharacterStateMachine> CreateStateMachine() override;
	};
} // namespace game
