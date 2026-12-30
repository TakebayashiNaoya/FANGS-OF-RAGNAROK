/**
 * @file EnemyAIStateMachine.cpp
 * @brief 敵のAIのステートマシンの実装
 */
#include "EnemyAIStateMachine.h"

#include "Core/GameTime.h"
#include "Core/Math/Math.h"


namespace game
{
	using namespace fangEngine;


	EnemyAIStateMachine::EnemyAIStateMachine()
		: StateMachineBase(enEnemyAIState_Num)
		, m_idleState(*this)
		, m_chaseState(*this)
		, m_attackState(*this)
		, m_coolDownState(*this)
	{
	}


	void EnemyAIStateMachine::SetSituation(const core::Vector3& position, const core::Vector3& targetPosition, bool isDead, bool isTargetDead, bool isAttacking)
	{
		m_position       = position;
		m_targetPosition = targetPosition;
		m_isDead         = isDead;
		m_isTargetDead   = isTargetDead;
		m_isAttacking    = isAttacking;

		m_command = CharacterCommand{};
		m_elapsedSeconds += core::GameTime::GetInstance().GetDeltaTime();
	}


	void EnemyAIStateMachine::MoveToTarget(float moveAmount)
	{
		m_command.moveDirection = core::Normalize(GetToTargetOnGround());
		m_command.moveAmount    = moveAmount;
	}


	void EnemyAIStateMachine::TurnToTarget()
	{
		m_command.moveDirection = core::Normalize(GetToTargetOnGround());
	}


	void EnemyAIStateMachine::RequestAttack(bool isSecondAttack)
	{
		if (isSecondAttack) {
			m_command.isSecondAttackRequested = true;
		}
		else {
			m_command.isAttackRequested = true;
		}
	}


	std::optional<std::uint32_t> EnemyAIStateMachine::GetChangeState()
	{
		const EnEnemyAIState currentState     = static_cast<EnEnemyAIState>(GetCurrentStateId());
		const float          distanceToTarget = core::Length(GetToTargetOnGround());

		const std::optional<EnEnemyAIState> changeState = SelectChangeState(currentState, m_isDead, m_isTargetDead, distanceToTarget, m_isAttacking, m_elapsedSeconds);
		if (changeState.has_value() == false) return std::nullopt;

		m_elapsedSeconds = 0.0f;
		return *changeState;
	}


	core::Vector3 EnemyAIStateMachine::GetToTargetOnGround() const
	{
		return core::ProjectOnPlane(m_targetPosition - m_position, core::Vector3::UP);
	}
} // namespace game
