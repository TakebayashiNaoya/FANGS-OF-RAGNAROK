/**
 * @file WolfIState.h
 * @brief 狼のステート
 */
#pragma once
#include "Core/Math/Quaternion.h"

#include "StateMachine/StateMachineBase.h"


namespace game
{
	class WolfStateMachine;


	// 先頭の4つは歩き方。先頭(Idle)は最初に入るステートで、最後のNumはステートの数として基底へ渡す
	enum EnWolfState
	{
		enWolfState_Idle,
		enWolfState_Walk,
		enWolfState_Trot,
		enWolfState_Run,
		enWolfState_Attack,
		enWolfState_SecondAttack,
		enWolfState_ThirdAttack,
		enWolfState_JumpAttack,
		enWolfState_Dodge,
		enWolfState_Dead,
		enWolfState_Num,
	};


	/**
	 * @brief 狼のステートの基底クラス
	 * @details 全ステートに共通の形だけを持つ。移る先を選ぶ判断はWolfStateMachineに置く。
	 */
	class WolfIState : public IState
	{
	protected:
		WolfIState(WolfStateMachine& owner, EnWolfState stateId);


	protected:
		WolfStateMachine& m_owner;
	};




	/*************************************************************/


	/**
	 * @brief 待機
	 */
	class WolfIdleState : public WolfIState
	{
	public:
		explicit WolfIdleState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_Idle) {}

		void Enter() override;
		void Update() override;
		void Exit() override;
	};




	/*************************************************************/


	/**
	 * @brief 歩き
	 */
	class WolfWalkState : public WolfIState
	{
	public:
		explicit WolfWalkState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_Walk) {}

		void Enter() override;
		void Update() override;
		void Exit() override;
	};




	/*************************************************************/


	/**
	 * @brief 速歩き
	 */
	class WolfTrotState : public WolfIState
	{
	public:
		explicit WolfTrotState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_Trot) {}

		void Enter() override;
		void Update() override;
		void Exit() override;
	};




	/*************************************************************/


	/**
	 * @brief 走り
	 */
	class WolfRunState : public WolfIState
	{
	public:
		explicit WolfRunState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_Run) {}

		void Enter() override;
		void Update() override;
		void Exit() override;
	};




	/*************************************************************/


	/**
	 * @brief かみつき
	 * @details 入ってすぐはスティックの向きへ速く回り、そのあとはゆっくり回りながら、クリップのルートモーションで進む。
	 */
	class WolfAttackState : public WolfIState
	{
	public:
		explicit WolfAttackState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_Attack) {}

		void Enter() override;
		void Update() override;
		void Exit() override;


	private:
		float m_elapsedSeconds = 0.0f; // 入ってからの秒。入ってすぐだけ速く回すため
	};




	/*************************************************************/


	/**
	 * @brief コンボの2段目のかみつき
	 * @details 動かし方は1段目と同じ。
	 */
	class WolfSecondAttackState : public WolfIState
	{
	public:
		explicit WolfSecondAttackState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_SecondAttack) {}

		void Enter() override;
		void Update() override;
		void Exit() override;


	private:
		float m_elapsedSeconds = 0.0f; // 入ってからの秒。入ってすぐだけ速く回すため
	};




	/*************************************************************/


	/**
	 * @brief コンボの3段目の跳びかかり
	 * @details 動かし方は1段目と同じ。
	 */
	class WolfThirdAttackState : public WolfIState
	{
	public:
		explicit WolfThirdAttackState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_ThirdAttack) {}

		void Enter() override;
		void Update() override;
		void Exit() override;


	private:
		float m_elapsedSeconds = 0.0f; // 入ってからの秒。入ってすぐだけ速く回すため
	};




	/*************************************************************/


	/**
	 * @brief 走りからの跳びかかり
	 * @details 動かし方はかみつきと同じ。
	 */
	class WolfJumpAttackState : public WolfIState
	{
	public:
		explicit WolfJumpAttackState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_JumpAttack) {}

		void Enter() override;
		void Update() override;
		void Exit() override;


	private:
		float m_elapsedSeconds = 0.0f; // 入ってからの秒。入ってすぐだけ速く回すため
	};




	/*************************************************************/


	/**
	 * @brief 横への回避
	 * @details 横へ跳ぶクリップしかないため、体はカメラの正面へ回し、進む向きは体と分けてスティックの向きへ向ける。
	 */
	class WolfDodgeState : public WolfIState
	{
	public:
		explicit WolfDodgeState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_Dodge) {}

		void Enter() override;
		void Update() override;
		void Exit() override;


	private:
		fangEngine::core::Quaternion m_travelRotation{}; // クリップの動きをワールドへ向ける回転。Enterで決め、跳ぶ間は変えない
	};




	/*************************************************************/


	/**
	 * @brief 死亡
	 * @details アニメーションを流し終えたら、倒れた姿勢のまま残る。
	 */
	class WolfDeadState : public WolfIState
	{
	public:
		explicit WolfDeadState(WolfStateMachine& owner) : WolfIState(owner, enWolfState_Dead) {}

		void Enter() override;
		void Update() override;
		void Exit() override;
	};
} // namespace game
