/**
 * @file CharacterStateMachine.cpp
 * @brief 全キャラクターに共通のステートマシンの実装
 */
#include "CharacterStateMachine.h"

#include "Character.h"


namespace game
{
	void CharacterStateMachine::PlayAnimation(std::string_view animationStateName, float fadeSeconds, bool syncPhase)
	{
		m_character.PlayAnimation(animationStateName, fadeSeconds, syncPhase);
	}


	bool CharacterStateMachine::IsPlayingAnimation() const
	{
		return m_character.IsPlayingAnimation();
	}


	bool CharacterStateMachine::IsIntervalEventActive(std::string_view name) const
	{
		return m_character.IsIntervalEventActive(name);
	}


	bool CharacterStateMachine::IsDead() const
	{
		return m_character.IsDead();
	}


	const fangEngine::core::Quaternion& CharacterStateMachine::GetRotation() const
	{
		return m_character.GetRotation();
	}


	void CharacterStateMachine::TurnTowards(const fangEngine::core::Quaternion& rotation, float turnSpeed)
	{
		m_character.TurnTowards(rotation, turnSpeed);
	}


	void CharacterStateMachine::SetBlendParameter(float value)
	{
		m_character.SetBlendParameter(value);
	}


	void CharacterStateMachine::MoveByCommand(float speed)
	{
		m_character.MoveByCommand(m_command, speed);
	}


	void CharacterStateMachine::MoveByRootMotion(const fangEngine::core::Quaternion& travelRotation)
	{
		m_character.MoveByRootMotion(travelRotation);
	}


	void CharacterStateMachine::ResetAttackHit()
	{
		m_character.ResetAttackHit();
	}


	void CharacterStateMachine::CheckAttackHit()
	{
		m_character.CheckAttackHit();
	}
} // namespace game
