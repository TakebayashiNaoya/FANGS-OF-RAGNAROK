/**
 * @file EnemyController.h
 * @brief 敵のキャラクターを操作する役
 */
#pragma once
#include "Character/ICharacterController.h"
#include "EnemyAIStateMachine.h"


namespace game
{
	/**
	 * @brief 敵のキャラクターを操作する役
	 * @details AIのステートマシンに状況を渡し、書かれた命令を体へ渡す。
	 */
	class EnemyController : public ICharacterController
	{
	public:
		/**
		 * @param target	追って噛みつく相手
		 */
		explicit EnemyController(const Character& target);
		void Update(const Character& character, CharacterCommand& command) override;


	private:
		const Character&	m_target;
		EnemyAIStateMachine	m_stateMachine;
	};
} // namespace game
