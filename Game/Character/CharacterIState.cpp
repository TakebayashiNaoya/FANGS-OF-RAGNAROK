/**
 * @file CharacterIState.cpp
 * @brief キャラクターのステートの実装
 */
#include "CharacterIState.h"
#include "CharacterStateMachine.h"


namespace game
{
	namespace
	{
		constexpr float GAIT_FADE_TIME = 0.25f; // 秒
	}


	CharacterLocomotionState::CharacterLocomotionState(CharacterStateMachine& owner, EnCharacterState ownState, const char* animationStateName, float speed)
		: CharacterIState(owner)
		, m_ownState(ownState)
		, m_animationStateId(owner.GetAnimationStateId(animationStateName))
		, m_speed(speed)
	{
	}


	void CharacterLocomotionState::Enter()
	{
		// 最初のステートは混ぜる相手がいないため、すぐに切り替える
		const std::uint32_t previousStateId = m_owner.GetPreviousStateId();
		const float         fadeSeconds     = previousStateId == StateMachineBase::MAX_STATE_COUNT ? 0.0f : GAIT_FADE_TIME;
		m_owner.PlayAnimation(m_animationStateId, fadeSeconds, ShouldSyncPhase(previousStateId, m_ownState));
	}


	void CharacterLocomotionState::Update()
	{
		m_owner.MoveByCommand(m_speed);
	}


	std::optional<EnCharacterState> CharacterLocomotionState::GetChangeState() const
	{
		return SelectChangeState(m_ownState, m_owner.GetCommand());
	}


	CharacterIdleState::CharacterIdleState(CharacterStateMachine& owner)
		: CharacterLocomotionState(owner, enCharacterState_Idle, "Idle", 0.0f)
	{
	}


	CharacterWalkState::CharacterWalkState(CharacterStateMachine& owner)
		: CharacterLocomotionState(owner, enCharacterState_Walk, "Walk", 0.94f)
	{
	}


	CharacterTrotState::CharacterTrotState(CharacterStateMachine& owner)
		: CharacterLocomotionState(owner, enCharacterState_Trot, "Trot", 2.4f)
	{
	}


	CharacterRunState::CharacterRunState(CharacterStateMachine& owner)
		: CharacterLocomotionState(owner, enCharacterState_Run, "Run", 5.6f)
	{
	}
} // namespace game
