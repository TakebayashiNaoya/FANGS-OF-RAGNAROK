/**
 * @file WolfIState.cpp
 * @brief 狼のステートの実装
 */
#include "WolfIState.h"
#include "WolfStateMachine.h"
#include "Core/GameTime.h"


namespace game
{
	namespace
	{
		constexpr float GAIT_FADE_TIME    = 0.25f; // アニメーションが切り替わるときにブレンドする時間
		constexpr float ATTACK_FADE_TIME  = 0.1f;  // すぐに攻撃できるよう、ブレンド時間は短め
		constexpr float DODGE_FADE_TIME   = 0.1f;  // すぐに避けられるよう、ブレンド時間は短め
		constexpr float RECOVER_FADE_TIME = 0.1f;  // 攻撃や回避の終わりから待機へ戻るときのブレンド時間

		// 向きを変える速さ(ラジアン毎秒)。一度に向きを変えると向きが飛んで見えるため、短い時間で回す
		constexpr float QUICK_TURN_SPEED  = fangEngine::core::DegreesToRadians(720.0f); // 攻撃の入りで向き直る速さ
		constexpr float ATTACK_TURN_SPEED = fangEngine::core::DegreesToRadians(180.0f); // 攻撃の間にスティックの向きへ回る速さ
		constexpr float QUICK_TURN_TIME   = 0.25f;                                      // 攻撃に入ってから速く回す秒


		/**
		 * @brief 攻撃の間、スティックを倒していればその向きへ回る。入ってすぐだけ速く回す
		 */
		void TurnTowardsStickWhileAttacking(WolfStateMachine& owner, float elapsedSeconds)
		{
			const CharacterCommand& command = owner.GetCommand();
			if (command.IsMoving() == false) return;
			const float turnSpeed = elapsedSeconds < QUICK_TURN_TIME ? QUICK_TURN_SPEED : ATTACK_TURN_SPEED;
			owner.TurnTowards(fangEngine::core::Quaternion::LookRotation(command.moveDirection), turnSpeed);
		}

		// 足が滑らないよう、クリップの速さにそろえている。
		constexpr float WALK_SPEED = 0.94f;
		constexpr float TROT_SPEED = 2.4f;
		constexpr float RUN_SPEED  = 5.6f;

		// アニメーションの再生の速さの倍率。
		// 歩き方は、足が滑らないよう進む速さにも同じ倍率を掛ける。
		constexpr float IDLE_ANIMATION_SPEED          = 1.2f;
		constexpr float WALK_ANIMATION_SPEED          = 1.2f;
		constexpr float TROT_ANIMATION_SPEED          = 1.2f;
		constexpr float RUN_ANIMATION_SPEED           = 1.2f;
		constexpr float ATTACK_ANIMATION_SPEED        = 1.2f;
		constexpr float SECOND_ATTACK_ANIMATION_SPEED = 1.2f;
		constexpr float THIRD_ATTACK_ANIMATION_SPEED  = 1.2f;
		constexpr float JUMP_ATTACK_ANIMATION_SPEED   = 1.2f;
		constexpr float DODGE_ANIMATION_SPEED         = 2.0f;

		// 跳びかかりはクリップのままだと1.93mしか跳ばないため、走りからはルートモーションを伸ばして遠くまで届かせる
		constexpr float JUMP_ATTACK_DISTANCE_SCALE = 2.0f;
		// 回避のクリップは2mしか跳ばないため、同じく伸ばす
		constexpr float DODGE_DISTANCE_SCALE = 2.0f;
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
		// 攻撃や回避の終わりと待機は立ち方が違い、長く混ぜると足が地面を滑って見えるため、短くつなぐ
		const std::uint32_t previousStateId = m_owner.GetPreviousStateId();
		float fadeSeconds = GAIT_FADE_TIME;
		if (previousStateId == StateMachineBase::MAX_STATE_COUNT) {
			fadeSeconds = 0.0f;
		}
		else if (previousStateId == enWolfState_Attack || previousStateId == enWolfState_SecondAttack || previousStateId == enWolfState_ThirdAttack || previousStateId == enWolfState_JumpAttack || previousStateId == enWolfState_Dodge) {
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
		// 連打でかみつき直すたびにも、入ってすぐ倒した向きへ向き直る
		m_elapsedSeconds = 0.0f;
		m_owner.PlayAnimation("Attack", ATTACK_FADE_TIME, ATTACK_ANIMATION_SPEED);
	}


	void WolfAttackState::Update()
	{
		m_owner.MoveByRootMotion(m_owner.GetRotation());
		m_elapsedSeconds += fangEngine::core::GameTime::GetInstance().GetDeltaTime();
		TurnTowardsStickWhileAttacking(m_owner, m_elapsedSeconds);
	}


	void WolfAttackState::Exit()
	{
	}


	/*************************************************************/


	void WolfSecondAttackState::Enter()
	{
		m_elapsedSeconds = 0.0f;
		m_owner.PlayAnimation("SecondAttack", ATTACK_FADE_TIME, SECOND_ATTACK_ANIMATION_SPEED);
	}


	void WolfSecondAttackState::Update()
	{
		m_owner.MoveByRootMotion(m_owner.GetRotation());
		m_elapsedSeconds += fangEngine::core::GameTime::GetInstance().GetDeltaTime();
		TurnTowardsStickWhileAttacking(m_owner, m_elapsedSeconds);
	}


	void WolfSecondAttackState::Exit()
	{
	}


	/*************************************************************/


	void WolfThirdAttackState::Enter()
	{
		m_elapsedSeconds = 0.0f;
		m_owner.PlayAnimation("ThirdAttack", ATTACK_FADE_TIME, THIRD_ATTACK_ANIMATION_SPEED);
	}


	void WolfThirdAttackState::Update()
	{
		// 左右のかみつきで前へ出たあとのため、跳びかかりのクリップを伸ばさずに使う
		m_owner.MoveByRootMotion(m_owner.GetRotation());
		m_elapsedSeconds += fangEngine::core::GameTime::GetInstance().GetDeltaTime();
		TurnTowardsStickWhileAttacking(m_owner, m_elapsedSeconds);
	}


	void WolfThirdAttackState::Exit()
	{
	}


	/*************************************************************/


	void WolfJumpAttackState::Enter()
	{
		m_elapsedSeconds = 0.0f;
		m_owner.PlayAnimation("JumpAttack", ATTACK_FADE_TIME, JUMP_ATTACK_ANIMATION_SPEED);
	}


	void WolfJumpAttackState::Update()
	{
		m_owner.MoveByRootMotion(m_owner.GetRotation(), JUMP_ATTACK_DISTANCE_SCALE);
		m_elapsedSeconds += fangEngine::core::GameTime::GetInstance().GetDeltaTime();
		TurnTowardsStickWhileAttacking(m_owner, m_elapsedSeconds);
	}


	void WolfJumpAttackState::Exit()
	{
	}


	/*************************************************************/


	void WolfDodgeState::Enter()
	{
		// 体は今の向きのまま跳ぶ。前後左右のクリップを、体から見た跳ぶ向きの角度で混ぜる
		const CharacterCommand& command    = m_owner.GetCommand();
		const float             dodgeAngle = WolfStateMachine::CalculateDodgeAngle(m_owner.GetRotation(), command.dodgeDirection);
		m_owner.SetBlendParameter(dodgeAngle);
		m_owner.PlayAnimation("Dodge", DODGE_FADE_TIME, DODGE_ANIMATION_SPEED);

		// ルートモーションは重い方のクリップから出るため、そのクリップの進む向きを跳ぶ向きへ合わせる
		// 2本を混ぜて出すと、斜めで距離が縮むため
		const EnDodgeSide side = WolfStateMachine::SelectDodgeSide(dodgeAngle);
		m_travelRotation = WolfStateMachine::CalculateDodgeTravelRotation(side, command.dodgeDirection);
	}


	void WolfDodgeState::Update()
	{
		m_owner.MoveByRootMotion(m_travelRotation, DODGE_DISTANCE_SCALE);
	}


	void WolfDodgeState::Exit()
	{
	}
} // namespace game
