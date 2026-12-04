/**
 * @file Wolf.h
 * @brief 狼のキャラクター
 */
#pragma once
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
		explicit Wolf(std::unique_ptr<ICharacterController> controller);
	};
} // namespace game
