/**
 * @file CharacterIState.h
 * @brief キャラクターのステート
 */
#pragma once
#include <cstdint>
#include <optional>
#include "Core/Math/Vector.h"
#include "Resource/Animation/AnimationSet.h"
#include "StateMachine/IState.h"
#include "CharacterCommand.h"


namespace game
{
	class CharacterStateMachine;


	// 先頭の4つは歩き方。ShouldSyncPhaseとSelectGaitが並びを使う
	enum EnCharacterState
	{
		enCharacterState_Idle,
		enCharacterState_Walk,
		enCharacterState_Trot,
		enCharacterState_Run,
		enCharacterState_Num,
	};


	/**
	 * @brief キャラクターのステートの基底クラス
	 */
	class CharacterIState : public IState
	{
	public:
		void Enter() override {}
		void Update() override {}
		void Exit() override {}

		/** @brief 移る先のステート。替えないなら空 */
		virtual std::optional<EnCharacterState> GetChangeState() const = 0;


	protected:
		explicit CharacterIState(CharacterStateMachine& owner) : m_owner(owner) {}


	protected:
		CharacterStateMachine& m_owner;
	};




	/*************************************************************/


	/**
	 * @brief 歩き方のステートの共通の基底クラス
	 * @details 歩き方ごとに違うのは、アニメと速さだけ。
	 */
	class CharacterLocomotionState : public CharacterIState
	{
	public:
		void Enter() override;
		void Update() override;
		std::optional<EnCharacterState> GetChangeState() const override;


		/** @brief 今のステートとスティックの倒し具合から、歩き方を選ぶ */
		static EnCharacterState SelectGait(EnCharacterState currentState, bool isMoving, float moveAmount)
		{
			if (isMoving == false) return enCharacterState_Idle;

			// 境目の上で行ったり来たりしないよう、下がるときは幅だけ手前で切り替える
			const float runThreshold = currentState == enCharacterState_Run ? RUN_MOVE_AMOUNT - GAIT_HYSTERESIS : RUN_MOVE_AMOUNT;
			if (moveAmount >= runThreshold) return enCharacterState_Run;
			const bool  isTrotOrFaster = currentState == enCharacterState_Trot || currentState == enCharacterState_Run;
			const float trotThreshold  = isTrotOrFaster ? TROT_MOVE_AMOUNT - GAIT_HYSTERESIS : TROT_MOVE_AMOUNT;
			if (moveAmount >= trotThreshold) return enCharacterState_Trot;
			return enCharacterState_Walk;
		}

		/**
		 * @brief 足の運びをそろえてつなぐか
		 * @details 足の着く割合をそろえてあるのは、移動のクリップどうしだけ。
		 */
		static bool ShouldSyncPhase(std::uint32_t previousStateId, EnCharacterState nextState)
		{
			return IsMovingGait(previousStateId) && IsMovingGait(nextState);
		}

		static std::optional<EnCharacterState> SelectChangeState(EnCharacterState ownState, const CharacterCommand& command)
		{
			const bool             isMoving = fangEngine::core::LengthSquared(command.moveDirection) > 0.0f;
			const EnCharacterState gait     = SelectGait(ownState, isMoving, command.moveAmount);
			if (gait == ownState) return std::nullopt;
			return gait;
		}


	protected:
		/**
		 * @param speed	メートル毎秒。足が滑らないよう、クリップの速さにそろえる
		 */
		CharacterLocomotionState(CharacterStateMachine& owner, EnCharacterState ownState, const char* animationStateName, float speed);


	private:
		static constexpr float TROT_MOVE_AMOUNT = 0.45f;
		static constexpr float RUN_MOVE_AMOUNT  = 0.85f;
		static constexpr float GAIT_HYSTERESIS  = 0.05f;

		static bool IsMovingGait(std::uint32_t stateId)
		{
			return stateId == enCharacterState_Walk || stateId == enCharacterState_Trot || stateId == enCharacterState_Run;
		}


	private:
		EnCharacterState					m_ownState;
		fangEngine::resource::StateId		m_animationStateId;
		float								m_speed;
	};


	class CharacterIdleState : public CharacterLocomotionState
	{
	public:
		explicit CharacterIdleState(CharacterStateMachine& owner);
	};


	class CharacterWalkState : public CharacterLocomotionState
	{
	public:
		explicit CharacterWalkState(CharacterStateMachine& owner);
	};


	class CharacterTrotState : public CharacterLocomotionState
	{
	public:
		explicit CharacterTrotState(CharacterStateMachine& owner);
	};


	class CharacterRunState : public CharacterLocomotionState
	{
	public:
		explicit CharacterRunState(CharacterStateMachine& owner);
	};
} // namespace game
