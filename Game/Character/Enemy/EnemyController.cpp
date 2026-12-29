/**
 * @file EnemyController.cpp
 * @brief 敵のキャラクターを操作する役の実装
 */
#include "EnemyController.h"

#include "Character/Character.h"


namespace game
{
	void EnemyController::Update(const Character& character, CharacterCommand& command)
	{
		const Character* target = character.GetTarget();
		m_stateMachine.SetSituation(character.GetPosition(), target->GetPosition(), character.IsDead(), target->IsDead(), character.IsAttacking());
		m_stateMachine.Update();
		command = m_stateMachine.GetCommand();
	}
} // namespace game
