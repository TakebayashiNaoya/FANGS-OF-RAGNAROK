/**
 * @file EnemyAIIState.cpp
 * @brief 敵のAIのステートの実装
 */
#include "EnemyAIIState.h"

#include "EnemyAIStateMachine.h"


namespace game
{
	namespace
	{
		constexpr float CHASE_MOVE_AMOUNT = 0.3f;  // 狼が歩きになる倒し具合。速歩きは0.45から
		constexpr float AIM_SECONDS       = 0.25f; // 噛みつきの入りだけ相手へ向かせる
	}


	EnemyAIIState::EnemyAIIState(EnemyAIStateMachine& owner, EnEnemyAIState stateId)
		: IState(owner, stateId)
		, m_owner(owner)
	{
	}




	/*************************************************************/


	void EnemyAIIdleState::Enter()
	{
	}


	void EnemyAIIdleState::Update()
	{
	}


	void EnemyAIIdleState::Exit()
	{
	}




	/*************************************************************/


	void EnemyAIChaseState::Enter()
	{
	}


	void EnemyAIChaseState::Update()
	{
		m_owner.MoveToTarget(CHASE_MOVE_AMOUNT);
	}


	void EnemyAIChaseState::Exit()
	{
	}




	/*************************************************************/


	void EnemyAIAttackState::Enter()
	{
		// 毎フレーム頼むと狼がコンボにつなぐため、入ったときに1回だけ頼む
		m_owner.RequestAttack(m_random() % 2 == 0);
	}


	void EnemyAIAttackState::Update()
	{
		if (m_owner.GetElapsedSeconds() < AIM_SECONDS) {
			m_owner.TurnToTarget();
		}
	}


	void EnemyAIAttackState::Exit()
	{
	}




	/*************************************************************/


	void EnemyAICoolDownState::Enter()
	{
	}


	void EnemyAICoolDownState::Update()
	{
	}


	void EnemyAICoolDownState::Exit()
	{
	}
} // namespace game
