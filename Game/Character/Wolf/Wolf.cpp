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

		constexpr const char* ATTACK_BONE_NAME = "Tongue03"; // 攻撃の球を付ける骨。舌の先が口の真ん中にある
	}


	Wolf::Wolf(std::unique_ptr<ICharacterController> controller, const std::filesystem::path& parameterFilePath, std::uint8_t collisionLayer, std::uint8_t attackCollisionLayer, const fangEngine::core::Vector3& startPosition)
		: Character(std::move(controller), MODEL_FILE_PATH, ANIMATION_SET_FILE_PATH, parameterFilePath, collisionLayer, attackCollisionLayer, ATTACK_BONE_NAME, CAPSULE_RADIUS, CAPSULE_HEIGHT, startPosition)
	{
	}


	std::unique_ptr<CharacterStateMachine> Wolf::CreateStateMachine()
	{
		return std::make_unique<WolfStateMachine>(*this);
	}
} // namespace game
