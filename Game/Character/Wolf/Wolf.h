/**
 * @file Wolf.h
 * @brief 狼のキャラクター
 */
#pragma once
#include <cstdint>
#include <filesystem>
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
		Wolf(std::unique_ptr<ICharacterController> controller, const std::filesystem::path& parameterFilePath, std::uint8_t collisionLayer, std::uint8_t attackCollisionLayer, const fangEngine::core::Vector3& startPosition, const fangEngine::core::Quaternion& startRotation, const Character* target);


	protected:
		std::unique_ptr<CharacterStateMachine> CreateStateMachine() override;
	};
} // namespace game
