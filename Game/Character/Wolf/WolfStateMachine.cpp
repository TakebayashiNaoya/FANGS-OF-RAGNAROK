/**
 * @file WolfStateMachine.cpp
 * @brief 狼のステートマシンの実装
 */
#include "WolfStateMachine.h"


namespace game
{
	WolfStateMachine::WolfStateMachine(Character& character)
		: CharacterStateMachine(character, enWolfState_Num)
		, m_idleState(*this)
		, m_walkState(*this)
		, m_trotState(*this)
		, m_runState(*this)
		, m_attackState(*this)
		, m_secondAttackState(*this)
		, m_thirdAttackState(*this)
		, m_jumpAttackState(*this)
		, m_dodgeState(*this)
	{
	}


	std::optional<std::uint32_t> WolfStateMachine::GetChangeState()
	{
		const EnWolfState                currentState = static_cast<EnWolfState>(GetCurrentStateId());
		const std::optional<EnWolfState> changeState  = SelectChangeState(currentState, GetCommand(), IsPlayingAnimation(), IsIntervalEventActive("Cancel"), IsIntervalEventActive("Combo"));
		if (changeState.has_value() == false) return std::nullopt;
		return *changeState;
	}
} // namespace game
