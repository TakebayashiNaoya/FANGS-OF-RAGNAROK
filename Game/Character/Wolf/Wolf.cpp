/**
 * @file Wolf.cpp
 * @brief 狼のキャラクターの実装
 */
#include "Wolf.h"
#include <utility>
#include "WolfStateMachine.h"


namespace game
{
	namespace
	{
		constexpr const wchar_t* MODEL_FILE_PATH         = L"Assets/Models/Wolf/Wolf.fmodel";       // 作業フォルダから見たパス
		constexpr const wchar_t* ANIMATION_SET_FILE_PATH = L"Assets/Models/Wolf/Wolf.animset.json"; // 作業フォルダから見たパス

		constexpr float CAPSULE_RADIUS	= 0.45f;
		constexpr float CAPSULE_HEIGHT	= 1.0f;
	}


	Wolf::Wolf(std::unique_ptr<ICharacterController> controller, std::uint8_t collisionLayer, const fangEngine::core::Vector3& startPosition)
		: Character(std::move(controller), MODEL_FILE_PATH, ANIMATION_SET_FILE_PATH, collisionLayer, CAPSULE_RADIUS, CAPSULE_HEIGHT, startPosition)
	{
	}


	std::unique_ptr<CharacterStateMachine> Wolf::CreateStateMachine()
	{
		return std::make_unique<WolfStateMachine>(*this);
	}
} // namespace game
