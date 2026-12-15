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
		, m_deadState(*this)
	{
	}


	std::optional<std::uint32_t> WolfStateMachine::GetChangeState()
	{
		const EnWolfState currentState = static_cast<EnWolfState>(GetCurrentStateId());

		// 攻撃と回避の途中で押した攻撃は覚えておき、Combo区間に入ったフレームに押したことにする
		CharacterCommand command = GetCommand();
		m_isAttackBuffered = BufferAttackRequest(currentState, m_isAttackBuffered, command);
		command.isAttackRequested = command.isAttackRequested || m_isAttackBuffered;

		const std::optional<EnWolfState> changeState = SelectChangeState(currentState, command, IsPlayingAnimation(), IsIntervalEventActive("Cancel"), IsIntervalEventActive("Combo"), IsDead());
		if (changeState.has_value() == false) return std::nullopt;

		// 次のステートへは、覚えた攻撃を持ち越さない
		m_isAttackBuffered = false;
		return *changeState;
	}
} // namespace game
