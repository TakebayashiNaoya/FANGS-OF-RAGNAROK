/**
 * @file Wolf.cpp
 * @brief 狼のキャラクターの実装
 */
#include "Wolf.h"
#include <utility>


namespace game
{
	namespace
	{
		constexpr const wchar_t* MODEL_FILE_PATH = L"Assets/Models/Wolf/Wolf.fmodel"; // 作業フォルダから見たパス
	}


	Wolf::Wolf(std::unique_ptr<ICharacterController> controller)
		: Character(std::move(controller), MODEL_FILE_PATH)
	{
	}
} // namespace game
