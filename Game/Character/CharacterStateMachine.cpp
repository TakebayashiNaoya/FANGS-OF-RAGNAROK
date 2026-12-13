/**
 * @file CharacterStateMachine.cpp
 * @brief キャラクターのステートマシンの実装
 */
#include "CharacterStateMachine.h"
#include "Animation/Animator.h"
#include "Character.h"


namespace game
{
	CharacterStateMachine::CharacterStateMachine(Character& character, fangEngine::animation::Animator& animator, const fangEngine::resource::AnimationSet& animationSet)
		: m_character(character)
		, m_animator(animator)
		, m_animationSet(animationSet)
		, m_idleState(*this)
		, m_walkState(*this)
		, m_trotState(*this)
		, m_runState(*this)
	{
		AddState(enCharacterState_Idle, m_idleState);
		AddState(enCharacterState_Walk, m_walkState);
		AddState(enCharacterState_Trot, m_trotState);
		AddState(enCharacterState_Run, m_runState);
		ChangeState(enCharacterState_Idle);
	}


	fangEngine::resource::StateId CharacterStateMachine::GetAnimationStateId(std::string_view name) const
	{
		return m_animationSet.GetStateId(name);
	}


	void CharacterStateMachine::PlayAnimation(fangEngine::resource::StateId animationStateId, float fadeSeconds, bool syncPhase)
	{
		m_animator.Play(animationStateId, fadeSeconds, syncPhase);
	}


	void CharacterStateMachine::MoveByCommand(float speed)
	{
		m_character.MoveByCommand(m_command, speed);
	}


	std::optional<std::uint32_t> CharacterStateMachine::GetChangeState()
	{
		// 登録したのはCharacterIStateだけのため、下の型へ戻せる
		const CharacterIState&                currentState = static_cast<CharacterIState&>(GetCurrentState());
		const std::optional<EnCharacterState> changeState  = currentState.GetChangeState();
		if (changeState.has_value() == false) return std::nullopt;
		return *changeState;
	}
} // namespace game
