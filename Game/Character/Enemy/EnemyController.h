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
		void Update(const Character& character, CharacterCommand& command) override;


	private:
		EnemyAIStateMachine m_stateMachine;
	};
} // namespace game
