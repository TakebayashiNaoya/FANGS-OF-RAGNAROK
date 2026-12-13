/**
 * @file WolfIState.cpp
 * @brief 狼のステートの実装
 */
#include "WolfIState.h"
#include "WolfStateMachine.h"


namespace game
{
	namespace
	{
		constexpr float GAIT_FADE_TIME    = 0.25f; // アニメーションが切り替わるときにブレンドする時間
		constexpr float ATTACK_FADE_TIME  = 0.1f;  // すぐに攻撃できるよう、ブレンド時間は短め
		constexpr float RECOVER_FADE_TIME = 0.1f;  // 攻撃の終わりから待機へ戻るときのブレンド時間

		// 足が滑らないよう、クリップの速さにそろえている。
		constexpr float WALK_SPEED = 0.94f;
		constexpr float TROT_SPEED = 2.4f;
		constexpr float RUN_SPEED  = 5.6f;

		// アニメーションの再生の速さの倍率。
		// 歩き方は、足が滑らないよう進む速さにも同じ倍率を掛ける。
		constexpr float IDLE_ANIMATION_SPEED        = 1.2f;
		constexpr float WALK_ANIMATION_SPEED        = 1.2f;
		constexpr float TROT_ANIMATION_SPEED        = 1.2f;
		constexpr float RUN_ANIMATION_SPEED         = 1.2f;
		constexpr float ATTACK_ANIMATION_SPEED      = 1.2f;
		constexpr float JUMP_ATTACK_ANIMATION_SPEED = 1.2f;
	}


	WolfIState::WolfIState(WolfStateMachine& owner, EnWolfState stateId)
		: IState(owner, stateId)
		, m_owner(owner)
	{
	}


	/*************************************************************/


	void WolfIdleState::Enter()
	{
		// 最初のステートは混ぜる相手がいないため、すぐに切り替える
		// 攻撃の終わりと待機は立ち方が違い、長く混ぜると足が地面を滑って見えるため、短くつなぐ
		const std::uint32_t previousStateId = m_owner.GetPreviousStateId();
		float fadeSeconds = GAIT_FADE_TIME;
		if (previousStateId == StateMachineBase::MAX_STATE_COUNT) {
			fadeSeconds = 0.0f;
		}
		else if (previousStateId == enWolfState_Attack || previousStateId == enWolfState_JumpAttack) {
			fadeSeconds = RECOVER_FADE_TIME;
		}
		m_owner.PlayAnimation("Idle", fadeSeconds, IDLE_ANIMATION_SPEED);
	}


	void WolfIdleState::Update()
	{
		// 止まりきるまでは、速さを落としながら前へ進む
		m_owner.MoveByCommand(0.0f);
	}


	void WolfIdleState::Exit()
	{
	}


	/*************************************************************/


	void WolfWalkState::Enter()
	{
		m_owner.PlayAnimation("Walk", GAIT_FADE_TIME, WALK_ANIMATION_SPEED, true);
	}


	void WolfWalkState::Update()
	{
		m_owner.MoveByCommand(WALK_SPEED * WALK_ANIMATION_SPEED);
	}


	void WolfWalkState::Exit()
	{
	}


	/*************************************************************/


	void WolfTrotState::Enter()
	{
		m_owner.PlayAnimation("Trot", GAIT_FADE_TIME, TROT_ANIMATION_SPEED, true);
	}


	void WolfTrotState::Update()
	{
		m_owner.MoveByCommand(TROT_SPEED * TROT_ANIMATION_SPEED);
	}


	void WolfTrotState::Exit()
	{
	}


	/*************************************************************/


	void WolfRunState::Enter()
	{
		m_owner.PlayAnimation("Run", GAIT_FADE_TIME, RUN_ANIMATION_SPEED, true);
	}


	void WolfRunState::Update()
	{
		m_owner.MoveByCommand(RUN_SPEED * RUN_ANIMATION_SPEED);
	}


	void WolfRunState::Exit()
	{
	}


	/*************************************************************/


	void WolfAttackState::Enter()
	{
		m_owner.PlayAnimation("Attack", ATTACK_FADE_TIME, ATTACK_ANIMATION_SPEED);
	}


	void WolfAttackState::Update()
	{
		m_owner.MoveByRootMotion();
	}


	void WolfAttackState::Exit()
	{
	}


	/*************************************************************/


	void WolfJumpAttackState::Enter()
	{
		m_owner.PlayAnimation("JumpAttack", ATTACK_FADE_TIME, JUMP_ATTACK_ANIMATION_SPEED);
	}


	void WolfJumpAttackState::Update()
	{
		m_owner.MoveByRootMotion();
	}


	void WolfJumpAttackState::Exit()
	{
	}
} // namespace game
