/**
 * @file CharacterStateMachine.h
 * @brief キャラクターのステートマシン
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string_view>
#include "Resource/Animation/AnimationSet.h"
#include "StateMachine/StateMachineBase.h"
#include "CharacterCommand.h"
#include "CharacterIState.h"


namespace fangEngine::animation
{
	class Animator;
} // namespace fangEngine::animation


namespace game
{
	class Character;


	/**
	 * @brief キャラクターのステートマシン
	 * @details 移る先は今のステートに聞く。ステートが使う窓口をまとめて持ち、CharacterとAnimatorへ流す。
	 */
	class CharacterStateMachine : public StateMachineBase
	{
	public:
		CharacterStateMachine(Character& character, fangEngine::animation::Animator& animator, const fangEngine::resource::AnimationSet& animationSet);

		/** @brief このフレームの命令を渡す。Updateの前に呼ぶ */
		void SetCommand(const CharacterCommand& command) { m_command = command; }


		// ステートが使う
		const CharacterCommand& GetCommand() const { return m_command; }
		fangEngine::resource::StateId GetAnimationStateId(std::string_view name) const;
		void PlayAnimation(fangEngine::resource::StateId animationStateId, float fadeSeconds, bool syncPhase = false);
		void MoveByCommand(float speed);


	protected:
		std::optional<std::uint32_t> GetChangeState() override;


	private:
		Character&									m_character;
		fangEngine::animation::Animator&			m_animator;
		const fangEngine::resource::AnimationSet&	m_animationSet;
		CharacterCommand							m_command{};

		// ステートのコンストラクタがアニメを引くため、上の3つより下に置く
		CharacterIdleState							m_idleState;
		CharacterWalkState							m_walkState;
		CharacterTrotState							m_trotState;
		CharacterRunState							m_runState;
	};
} // namespace game
