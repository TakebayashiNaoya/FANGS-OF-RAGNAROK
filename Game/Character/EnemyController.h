/**
 * @file EnemyController.h
 * @brief 敵のキャラクターを操作する役
 */
#pragma once
#include "ICharacterController.h"


namespace game
{
	/**
	 * @brief 敵のキャラクターを操作する役
	 * @details 今は何も命令しない。当たりを確かめる相手として、その場で待機させるため。
	 */
	class EnemyController : public ICharacterController
	{
	public:
		void Update(const Character&, CharacterCommand&) override {}
	};
} // namespace game
