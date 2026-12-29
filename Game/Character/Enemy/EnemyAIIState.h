/**
 * @file EnemyAIIState.h
 * @brief 敵のAIのステート
 */
#pragma once
#include <random>

#include "StateMachine/StateMachineBase.h"


namespace game
{
	class EnemyAIStateMachine;


	// 先頭(Idle)は最初に入るステートで、最後のNumはステートの数として基底へ渡す
	enum EnEnemyAIState
	{
		enEnemyAIState_Idle,
		enEnemyAIState_Chase,
		enEnemyAIState_Attack,
		enEnemyAIState_CoolDown,
		enEnemyAIState_Num,
	};


	/**
	 * @brief 敵のAIのステートの基底クラス
	 * @details 遷移先を選ぶ判断はEnemyAIStateMachineが行う
	 */
	class EnemyAIIState : public IState
	{
	protected:
		EnemyAIIState(EnemyAIStateMachine& owner, EnEnemyAIState stateId);


	protected:
		EnemyAIStateMachine& m_owner;
	};




	/*************************************************************/


	/**
	 * @brief 何も頼まない。自分か相手が死んだあとに入る
	 */
	class EnemyAIIdleState : public EnemyAIIState
	{
	public:
		explicit EnemyAIIdleState(EnemyAIStateMachine& owner) : EnemyAIIState(owner, enEnemyAIState_Idle) {}

		void Enter() override;
		void Update() override;
		void Exit() override;
	};




	/*************************************************************/


	/**
	 * @brief 相手を追いかける
	 */
	class EnemyAIChaseState : public EnemyAIIState
	{
	public:
		explicit EnemyAIChaseState(EnemyAIStateMachine& owner) : EnemyAIIState(owner, enEnemyAIState_Chase) {}

		void Enter() override;
		void Update() override;
		void Exit() override;
	};




	/*************************************************************/


	/**
	 * @brief 左右どちらかのかみつきを1回だけ行う
	 */
	class EnemyAIAttackState : public EnemyAIIState
	{
	public:
		explicit EnemyAIAttackState(EnemyAIStateMachine& owner) : EnemyAIIState(owner, enEnemyAIState_Attack) {}

		void Enter() override;
		void Update() override;
		void Exit() override;


	private:
		std::minstd_rand m_random; // 左右を選ぶ
	};




	/*************************************************************/


	/**
	 * @brief 噛み終わってから、次に動くまで待つ
	 */
	class EnemyAICoolDownState : public EnemyAIIState
	{
	public:
		explicit EnemyAICoolDownState(EnemyAIStateMachine& owner) : EnemyAIIState(owner, enEnemyAIState_CoolDown) {}

		void Enter() override;
		void Update() override;
		void Exit() override;
	};
} // namespace game
