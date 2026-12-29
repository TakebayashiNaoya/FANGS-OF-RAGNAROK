/**
 * @file CharacterStateMachine.h
 * @brief 全キャラクターに共通のステートマシン
 */
#pragma once
#include <cstdint>
#include <string_view>

#include "Core/Math/Quaternion.h"

#include "StateMachine/StateMachineBase.h"
#include "CharacterCommand.h"


namespace game
{
	class Character;


	/**
	 * @brief 全キャラクターに共通のステートマシン
	 * @details ステートが使う窓口だけを持ち、Characterへ橋渡しする。ステートは派生のステートマシンが持つ。
	 */
	class CharacterStateMachine : public StateMachineBase
	{
	public:
		/**
		 * @brief このフレームの命令を渡す。Updateの前に呼ぶ
		 */
		void SetCommand(const CharacterCommand& command) { m_command = command; }
		/**
		 * @brief 攻撃のステートにいるか
		 */
		virtual bool IsAttacking() const = 0;


	public:
		//======================//
		// ステートが使う関数群 
		//======================//
		/**
		 * @brief このフレームの命令を返す
		 */
		const CharacterCommand& GetCommand() const { return m_command; }
		/**
		 * @brief 名前のステートのクリップを流す
		 * @param animationStateName	.animset.jsonに記載されているステートの名前
		 * @param fadeSeconds			前のクリップからブレンドする時間。0で切り替え
		 * @param syncPhase				足の着く割合をそろえる再生か。前の再生もtrueのときだけそろえる。移動のクリップだけtrue
		 */
		void PlayAnimation(std::string_view animationStateName, float fadeSeconds, bool syncPhase = false);
		/**
		 * @brief	アニメーションを流している途中かどうか
		 * @details	ループしないクリップを流している途中はtrue
		 */
		bool IsPlayingAnimation() const;
		/**
		 * @brief 流しているクリップが、名前の区間の中にいるか
		 * @param name	クリップの.jsonのintervalEventsに書いた区間の名前
		 */
		bool IsIntervalEventActive(std::string_view name) const;
		/**
		 * @brief HPが0か
		 */
		bool IsDead() const;
		/**
		 * @brief キャラクターの今の向き
		 */
		const fangEngine::core::Quaternion& GetRotation() const;
		/**
		 * @brief rotationへ、毎秒turnSpeedラジアンまで回る
		 */
		void TurnTowards(const fangEngine::core::Quaternion& rotation, float turnSpeed);
		/**
		 * @brief 再生中のステートで、クリップを混ぜる軸の値を置く。回避で前後左右のクリップを混ぜる角度などを渡す
		 */
		void SetBlendParameter(float value);
		/**
		 * @brief 命令の向きへspeedの速さで進む
		 */
		void MoveByCommand(float speed);
		/**
		 * @brief 再生中のクリップのルートモーションで進み、向きを変える
		 * @param travelRotation	クリップの動きをワールドへ向ける回転。攻撃は体の向き、回避は跳ぶ向きから決めた回転を渡す
		 * @details 移動の距離の倍率は、.animset.jsonのサンプルに書く。
		 */
		void MoveByRootMotion(const fangEngine::core::Quaternion& travelRotation);
		/**
		 * @brief 攻撃が当たったことを忘れる。攻撃のステートのEnterで呼ぶ
		 */
		void ResetAttackHit();
		/**
		 * @brief Hit区間の間、骨に付けた攻撃の球に重なった相手を調べる。1回の攻撃で当たるのは1体まで
		 */
		void CheckAttackHit();


	protected:
		CharacterStateMachine(Character& character, std::uint32_t stateCount)
			: StateMachineBase(stateCount)
			, m_character(character)
		{
		}


	private:
		Character&			m_character;
		CharacterCommand	m_command{};
	};
} // namespace game
