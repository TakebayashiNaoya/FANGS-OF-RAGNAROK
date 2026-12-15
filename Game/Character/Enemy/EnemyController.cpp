/**
 * @file EnemyController.cpp
 * @brief 敵のキャラクターを操作する役の実装
 */
#include "EnemyController.h"
#include "Character/Character.h"


namespace game
{
	EnemyController::EnemyController(const Character& target)
		: m_target(target)
	{
	}


	void EnemyController::Update(const Character& character, CharacterCommand& command)
	{
		m_stateMachine.SetSituation(character.GetPosition(), m_target.GetPosition(), character.IsDead(), m_target.IsDead(), character.IsAttacking());
		m_stateMachine.Update();
		command = m_stateMachine.GetCommand();
	}
} // namespace game
