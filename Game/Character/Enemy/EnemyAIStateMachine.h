/**
 * @file EnemyAIStateMachine.h
 * @brief 敵のAIのステートマシン
 */
#pragma once
#include <cstdint>
#include <optional>

#include "Core/Math/Vector.h"

#include "Character/CharacterCommand.h"

#include "StateMachine/StateMachineBase.h"
#include "EnemyAIIState.h"


namespace game
{
	/**
	 * @brief 敵のAIのステートマシン
	 */
	class EnemyAIStateMachine : public StateMachineBase
	{
	public:
		EnemyAIStateMachine();

		/**
		 * @brief このフレームの状況を覚え、命令を空に戻す。Updateの前に呼ぶ
		 * @param isAttacking	自分の体ステートマシンが攻撃のステートにいるか
		 */
		void SetSituation(const fangEngine::core::Vector3& position, const fangEngine::core::Vector3& targetPosition, bool isDead, bool isTargetDead, bool isAttacking);
		/**
		 * @brief ステートが書いた命令を返す
		 */
		const CharacterCommand& GetCommand() const { return m_command; }


		/**
		 * @brief 今のステートと状況から、移る先を選ぶ
		 * @param isAttacking		自分の体ステートマシンが攻撃のステートにいるか
		 * @param elapsedSeconds	今のステートに入ってからの経過時間
		 */
		static std::optional<EnEnemyAIState> SelectChangeState(EnEnemyAIState currentState, bool isDead, bool isTargetDead, float distanceToTarget, bool isAttacking, float elapsedSeconds)
		{
			// 死亡は最優先
			if (isDead || isTargetDead) {
				if (currentState == enEnemyAIState_Idle) return std::nullopt;
				return enEnemyAIState_Idle;
			}

			const bool isInAttackRange = distanceToTarget <= ATTACK_DISTANCE;
			switch (currentState) {
			case enEnemyAIState_Idle:
				return enEnemyAIState_Chase;
			case enEnemyAIState_Chase:
				if (isInAttackRange) return enEnemyAIState_Attack;
				return std::nullopt;
			case enEnemyAIState_Attack:
				if (isAttacking == false) return enEnemyAIState_CoolDown;
				return std::nullopt;
			case enEnemyAIState_CoolDown:
				if (elapsedSeconds < COOL_DOWN_SECONDS) return std::nullopt;
				return isInAttackRange ? enEnemyAIState_Attack : enEnemyAIState_Chase;
			default:
				return std::nullopt;
			}
		}


	public:
		//======================//
		// ステートが使う関数群
		//======================//
		/**
		 * @brief 今のステートに入ってからの経過時間
		 */
		float GetElapsedSeconds() const { return m_elapsedSeconds; }
		/**
		 * @brief 相手へ向かって、moveAmountの倒し具合で進む
		 */
		void MoveToTarget(float moveAmount);
		/**
		 * @brief 相手へ向く
		 */
		void TurnToTarget();
		/**
		 * @brief かみつく
		 * @param isSecondAttack	trueなら右、falseなら左
		 */
		void RequestAttack(bool isSecondAttack);


	protected:
		/**
		 * @brief 覚えた状況から遷移先を選び、遷移するなら経過時間を0に戻す
		 */
		std::optional<std::uint32_t> GetChangeState() override;


	private:
		/**
		 * @brief 相手への水平な向き。長さは相手までの水平な距離
		 */
		fangEngine::core::Vector3 GetToTargetOnGround() const;


	private:
		static constexpr float ATTACK_DISTANCE   = 1.8f; // 噛みつく間合い。カプセルの中心どうしの距離
		static constexpr float COOL_DOWN_SECONDS = 2.0f; // 噛み終わってから次に動くまでの時間


	private:
		EnemyAIIdleState			m_idleState;
		EnemyAIChaseState			m_chaseState;
		EnemyAIAttackState			m_attackState;
		EnemyAICoolDownState		m_coolDownState;

		// SetSituationで覚える、このフレームの状況
		fangEngine::core::Vector3	m_position{};
		fangEngine::core::Vector3	m_targetPosition{};
		bool						m_isDead       = false;
		bool						m_isTargetDead = false;
		bool						m_isAttacking  = false;

		CharacterCommand			m_command{};
		float						m_elapsedSeconds = 0.0f; // 今のステートに入ってからの経過時間
	};
} // namespace game
