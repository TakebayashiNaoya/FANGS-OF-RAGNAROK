/**
 * @file CharacterStateMachine.cpp
 * @brief 全キャラクターに共通のステートマシンの実装
 */
#include "CharacterStateMachine.h"
#include "Character.h"


namespace game
{
	void CharacterStateMachine::PlayAnimation(std::string_view animationStateName, float fadeSeconds, float speed, bool syncPhase)
	{
		m_character.PlayAnimation(animationStateName, fadeSeconds, speed, syncPhase);
	}


	bool CharacterStateMachine::IsPlayingAnimation() const
	{
		return m_character.IsPlayingAnimation();
	}


	void CharacterStateMachine::MoveByCommand(float speed)
	{
		m_character.MoveByCommand(m_command, speed);
	}


	void CharacterStateMachine::MoveByRootMotion()
	{
		m_character.MoveByRootMotion();
	}
} // namespace game
