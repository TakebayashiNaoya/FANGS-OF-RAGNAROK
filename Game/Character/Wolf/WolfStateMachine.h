/**
 * @file WolfStateMachine.h
 * @brief 狼のステートマシン
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>

#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"

#include "Character/CharacterCommand.h"
#include "Character/CharacterStateMachine.h"
#include "WolfIState.h"


namespace game
{
	// 回避で跳ぶ側
	enum EnDodgeSide
	{
		enDodgeSide_Forward,
		enDodgeSide_Backward,
		enDodgeSide_Left,
		enDodgeSide_Right,
	};


	/**
	 * @brief 狼のステートマシン
	 */
	class WolfStateMachine : public CharacterStateMachine
	{
	public:
		explicit WolfStateMachine(Character& character);

		/**
		 * @brief 攻撃のステートにいるか
		 */
		bool IsAttacking() const override { return IsAttackState(static_cast<EnWolfState>(GetCurrentStateId())); }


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
		 * @brief 今のステートと命令から、移る先を選ぶ
		 * @param isPlayingAnimation	ループしないクリップを流している途中か
		 * @param isCancelActive		流しているクリップがCancel区間(回避で止められる)の中か
		 * @param isComboActive			流しているクリップがCombo区間(攻撃で止められる)の中か
		 * @param isDead				HPが0か
		 */
		static std::optional<EnWolfState> SelectChangeState(EnWolfState currentState, const CharacterCommand& command, bool isPlayingAnimation, bool isCancelActive, bool isComboActive, bool isDead)
		{
			// 死亡は最優先
			if (currentState == enWolfState_Dead) return std::nullopt;
			if (isDead) return enWolfState_Dead;

			switch (currentState) {
			case enWolfState_Attack:
			case enWolfState_SecondAttack:
			case enWolfState_ThirdAttack:
			case enWolfState_JumpAttack:
			case enWolfState_Dodge:
				// キャンセル区間なら、回避を優先する
				if (command.IsDodgeRequested() && isCancelActive) return enWolfState_Dodge;
				// 攻撃は3コンボ
				if (command.isAttackRequested && isComboActive && currentState != enWolfState_ThirdAttack) {
					if (currentState == enWolfState_Attack) return enWolfState_SecondAttack;
					if (currentState == enWolfState_SecondAttack) return enWolfState_ThirdAttack;
					return enWolfState_Attack;
				}
				// スティックの倒し具合で歩き方を選ぶ
				if (isPlayingAnimation) return std::nullopt;
				return SelectGait(currentState, command.IsMoving(), command.moveAmount);

			default: {
				// 回避と攻撃を同じフレームに押したら回避を優先
				if (command.IsDodgeRequested()) return enWolfState_Dodge;
				// 走っているときだけ跳びかかる
				if (command.isAttackRequested) return currentState == enWolfState_Run ? enWolfState_JumpAttack : enWolfState_Attack;
				// 敵のAIが右のかみつきを選べるようにする
				if (command.isSecondAttackRequested) return enWolfState_SecondAttack;

				// スティックの倒し具合で歩き方を選ぶが、歩き方が変わらないときはnulloptを返す
				const EnWolfState gait = SelectGait(currentState, command.IsMoving(), command.moveAmount);
				if (gait == currentState) return std::nullopt;
				return gait;
			}
			}
		}

		/**
		 * @brief 攻撃のステートか。敵のAIが噛み終わりを知るのに使う
		 */
		static bool IsAttackState(EnWolfState state)
		{
			switch (state) {
			case enWolfState_Attack:
			case enWolfState_SecondAttack:
			case enWolfState_ThirdAttack:
			case enWolfState_JumpAttack:
				return true;
			default:
				return false;
			}
		}

		/**
		 * @brief 押した攻撃を覚えておくか。攻撃と回避の途中で押した攻撃は、ステートが替わるまで覚えておく
		 * @param isAttackBuffered	前のフレームまで覚えていたか
		 * @details Combo区間の前に押しても、区間に入ったところで次の段へ移れるようにするため。
		 * 歩き方は押せばすぐ攻撃へ移るため、覚えない。3段目は次の段へつながないため、覚えない。
		 */
		static bool BufferAttackRequest(EnWolfState currentState, bool isAttackBuffered, const CharacterCommand& command)
		{
			switch (currentState) {
			case enWolfState_Attack:
			case enWolfState_SecondAttack:
			case enWolfState_JumpAttack:
			case enWolfState_Dodge:
				return isAttackBuffered || command.isAttackRequested;
			default:
				return false;
			}
		}

		/**
		 * @brief 狼の向きから見た、跳ぶ向きの角度。前が0で右が+の度。-180〜180
		 * @details 回避のクリップを前後左右でブレンドする軸の値に使う。
		 */
		static float CalculateDodgeAngle(const fangEngine::core::Quaternion& rotation, const fangEngine::core::Vector3& dodgeDirection)
		{
			const float forwardAmount = fangEngine::core::Dot(dodgeDirection, fangEngine::core::Rotate(rotation, fangEngine::core::Vector3::FORWARD));
			const float rightAmount   = fangEngine::core::Dot(dodgeDirection, fangEngine::core::Rotate(rotation, fangEngine::core::Vector3::RIGHT));
			return fangEngine::core::RadiansToDegrees(std::atan2(rightAmount, forwardAmount));
		}

		/**
		 * @brief 跳ぶ向きの角度で、ブレンドの重い方になるクリップ
		 * @details ルートモーションは重い方の1本からだけ出るため、進む向きもこのクリップで合わせる。
		 * 境目はGetHeavierIndexと同じで、重みがちょうど半分なら軸の値の小さい方を選ぶ。
		 */
		static EnDodgeSide SelectDodgeSide(float dodgeAngle)
		{
			if (dodgeAngle <= -135.0f) return enDodgeSide_Backward;
			if (dodgeAngle <= -45.0f) return enDodgeSide_Left;
			if (dodgeAngle <= 45.0f) return enDodgeSide_Forward;
			if (dodgeAngle <= 135.0f) return enDodgeSide_Right;
			return enDodgeSide_Backward;
		}

		/**
		 * @brief 選んだクリップが進む向きを、跳ぶ向きに合わせる回転。ルートモーションをこの回転でワールドへ向ける
		 * @details クリップは前後左右の4つしかないため、体の向きとは別にこの回転で進めて、斜めへ跳ぶ。
		 */
		static fangEngine::core::Quaternion CalculateDodgeTravelRotation(EnDodgeSide side, const fangEngine::core::Vector3& dodgeDirection)
		{
			// 前へ進むクリップなら前がdodgeDirection、後ろならその逆。右なら前はdodgeDirection×上、左なら上×dodgeDirection
			fangEngine::core::Vector3 forward = dodgeDirection;
			switch (side) {
			case enDodgeSide_Forward:  forward = dodgeDirection; break;
			case enDodgeSide_Backward: forward = -dodgeDirection; break;
			case enDodgeSide_Left:     forward = fangEngine::core::Cross(fangEngine::core::Vector3::UP, dodgeDirection); break;
			case enDodgeSide_Right:    forward = fangEngine::core::Cross(dodgeDirection, fangEngine::core::Vector3::UP); break;
			}
			return fangEngine::core::Quaternion::LookRotation(forward, fangEngine::core::Vector3::UP);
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


	private:
		WolfIdleState			m_idleState;
		WolfWalkState			m_walkState;
		WolfTrotState			m_trotState;
		WolfRunState			m_runState;
		WolfAttackState			m_attackState;
		WolfSecondAttackState	m_secondAttackState;
		WolfThirdAttackState	m_thirdAttackState;
		WolfJumpAttackState		m_jumpAttackState;
		WolfDodgeState			m_dodgeState;
		WolfDeadState			m_deadState;
		bool					m_isAttackBuffered = false;	// 攻撃と回避の途中で押した攻撃を覚えているか
	};
} // namespace game
