/**
 * @file WolfStateMachine.h
 * @brief 狼のステートマシン
 */
#pragma once
#include <cstdint>
#include <optional>
#include "Core/Math/Vector.h"
#include "Character/CharacterCommand.h"
#include "Character/CharacterStateMachine.h"
#include "WolfIState.h"


namespace game
{
	/**
	 * @brief 狼のステートマシン
	 */
	class WolfStateMachine : public CharacterStateMachine
	{
	public:
		explicit WolfStateMachine(Character& character);


		/**
		 * @brief 今のステートとスティックの倒し具合から、歩き方を選ぶ
		 */
		static EnWolfState SelectGait(EnWolfState currentState, bool isMoving, float moveAmount)
		{
			if (isMoving == false) return enWolfState_Idle;

			// 境目の上で行ったり来たりしないよう、下がるときは幅だけ手前で切り替える
			const float runThreshold = currentState == enWolfState_Run ? RUN_MOVE_AMOUNT - GAIT_HYSTERESIS : RUN_MOVE_AMOUNT;
			if (moveAmount >= runThreshold) return enWolfState_Run;
			const bool  isTrotOrFaster = currentState == enWolfState_Trot || currentState == enWolfState_Run;
			const float trotThreshold  = isTrotOrFaster ? TROT_MOVE_AMOUNT - GAIT_HYSTERESIS : TROT_MOVE_AMOUNT;
			if (moveAmount >= trotThreshold) return enWolfState_Trot;
			return enWolfState_Walk;
		}

		/**
		 * @brief 足の運びをそろえてつなぐか
		 * @details 足の着く割合をそろえてあるのは、移動のクリップ同士だけ。
		 */
		static bool ShouldSyncPhase(std::uint32_t previousStateId, EnWolfState nextState)
		{
			return IsMovingGait(previousStateId) && IsMovingGait(nextState);
		}

		/**
		 * @brief 今のステートと命令から、移る先を選ぶ。替えないなら空
		 * @details どのステートからでも移る先(被弾や死亡)を足すときは、switchの前に優先順に書く。
		 */
		static std::optional<EnWolfState> SelectChangeState(EnWolfState currentState, const CharacterCommand& command, bool isPlayingAnimation)
		{
			switch (currentState) {
			case enWolfState_Attack:
			case enWolfState_JumpAttack:
				// 流し終えたら、そのときのスティックで歩き方を選ぶ。攻撃の前の歩き方は引き継がないため、下がるときの幅を使わない
				if (isPlayingAnimation) return std::nullopt;
				return SelectGait(enWolfState_Attack, command.IsMoving(), command.moveAmount);
			default: {
				// 攻撃を先に見る。走っているときだけ跳びかかる
				if (command.isAttackRequested) return currentState == enWolfState_Run ? enWolfState_JumpAttack : enWolfState_Attack;

				const EnWolfState gait = SelectGait(currentState, command.IsMoving(), command.moveAmount);
				if (gait == currentState) return std::nullopt;
				return gait;
			}
			}
		}


	protected:
		/**
		 * @brief 今のステートが移る先。ステートが持つ判断を呼ぶ
		 */
		std::optional<std::uint32_t> GetChangeState() override;


	private:
		static constexpr float TROT_MOVE_AMOUNT = 0.45f;	// スティックをこれ以上倒したら「トロット」、これ未満で「ウォーク」
		static constexpr float RUN_MOVE_AMOUNT  = 0.85f;	// スティックをこれ以上倒したら「ラン」、これ未満で「トロット」
		static constexpr float GAIT_HYSTERESIS  = 0.05f;	// 小刻みに切り替わらないようにする境界の遊び

		/** @brief 移動のステートか */
		static bool IsMovingGait(std::uint32_t stateId)
		{
			return stateId == enWolfState_Walk || stateId == enWolfState_Trot || stateId == enWolfState_Run;
		}


	private:
		WolfIdleState		m_idleState;
		WolfWalkState		m_walkState;
		WolfTrotState		m_trotState;
		WolfRunState		m_runState;
		WolfAttackState		m_attackState;
		WolfJumpAttackState	m_jumpAttackState;
	};
} // namespace game
