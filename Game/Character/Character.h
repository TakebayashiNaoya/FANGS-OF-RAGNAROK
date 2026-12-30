/**
 * @file Character.h
 * @brief プレイヤーと敵に共通のキャラクター
 */
#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string_view>

#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"

#include "GameObject/IGameObject.h"
#include "GameObject/ObjectRef.h"

#include "Physics/CharacterMover.h"
#include "Physics/Collider.h"

#include "Render/Scene/ModelRender.h"

#include "Animation/Animator.h"

#include "CharacterStateMachine.h"
#include "CharacterStatus.h"
#include "ICharacterController.h"


namespace game
{
	/**
	 * @brief プレイヤーと敵に共通のキャラクター
	 */
	class Character : public fangEngine::gameObject::IGameObject
	{
		// 体を動かす処理はステートから呼ぶ
		friend class CharacterStateMachine;


	public:
		/** @brief キャラクターの位置を返す */
		const fangEngine::core::Vector3& GetPosition() const { return m_mover->GetPosition(); }
		/** @brief 攻撃を受けて、今のHPを減らす */
		void Damage(int damage);
		/** @brief 今のHPが0か */
		bool IsDead() const { return m_status.IsDead(); }
		/** @brief HPなどの値。HPバーが読む */
		const CharacterStatus& GetStatus() const { return m_status; }
		/** @brief 攻撃中か */
		bool IsAttacking() const { return m_stateMachine->IsAttacking(); }
		/** @brief 狙う相手。いないか消えた後はnullptr */
		const Character* GetTarget() const { return m_target.Get(); }


	protected:
		/**
		 * @param capsuleHeight	半球を含めた全高
		 * @param target		狙う相手。いなければnullptr
		 */
		Character(std::unique_ptr<ICharacterController> controller, const std::filesystem::path& parameterFilePath, std::uint8_t collisionLayer, std::uint8_t attackCollisionLayer, const char* attackBoneName, float capsuleRadius, float capsuleHeight, const fangEngine::core::Vector3& startPosition, const fangEngine::core::Quaternion& startRotation, const Character* target);

		void Start() override;
		void Update() override final;

		/**
		 * @brief このキャラクターのステートマシンを作る
		 */
		virtual std::unique_ptr<CharacterStateMachine> CreateStateMachine() = 0;


	private:
		//=====================================//
		// CharacterStateMachineから呼ぶ関数群
		//=====================================//
		/**
		 * @brief 名前のステートのクリップを流す
		 */
		void PlayAnimation(std::string_view animationStateName, float fadeSeconds, bool syncPhase);
		/**
		 * @brief ループしないクリップを流している途中か
		 */
		bool IsPlayingAnimation() const;
		/**
		 * @brief 流しているクリップが、名前の区間の中にいるか
		 */
		bool IsIntervalEventActive(std::string_view name) const;
		/**
		 * @brief 今の向き
		 */
		const fangEngine::core::Quaternion& GetRotation() const { return m_rotation; }
		/**
		 * @brief rotationへ、毎秒turnSpeedラジアンまで回る
		 */
		void TurnTowards(const fangEngine::core::Quaternion& rotation, float turnSpeed);
		/**
		 * @brief 再生中のステートで、クリップを混ぜる軸の値を置く。回避で前後左右のクリップを混ぜる角度などを渡す
		 */
		void SetBlendParameter(float value);
		/**
		 * @brief 命令の向きへ、speedに寄せた速さで進む
		 */
		void MoveByCommand(const CharacterCommand& command, float speed);
		/**
		 * @brief 再生中のクリップのルートモーションで進み、向きを変える
		 * @param travelRotation	クリップの動きをワールドへ向ける回転。体の向きと分けて渡せる
		 */
		void MoveByRootMotion(const fangEngine::core::Quaternion& travelRotation);
		/**
		 * @brief 攻撃が当たったことを忘れる。攻撃のステートに入るときに呼ぶ
		 */
		void ResetAttackHit() { m_hasAttackHit = false; }
		/**
		 * @brief Hit区間の間、骨に付けた攻撃の球に重なった相手を調べる。1回の攻撃で当たるのは1体まで
		 */
		void CheckAttackHit();


	private:
		// 作るときに受け取る設定
		std::unique_ptr<ICharacterController>	m_controller;
		std::filesystem::path					m_parameterFilePath;
		std::uint8_t							m_collisionLayer;
		std::uint8_t							m_attackCollisionLayer;
		const char*								m_attackBoneName; // 攻撃の球を付ける骨
		float									m_capsuleRadius;
		float									m_capsuleHeight;
		fangEngine::core::Vector3				m_startPosition; // Startで足元を置く位置
		fangEngine::gameObject::ObjectRef<const Character> m_target;

		// Startで作る部品
		std::unique_ptr<fangEngine::physics::CharacterMover>	m_mover;
		std::unique_ptr<fangEngine::physics::Collider>			m_attackCollider; // 攻撃の当たりの球
		fangEngine::animation::BoneId							m_attackBone = 0;
		std::unique_ptr<fangEngine::render::ModelRender>		m_modelRender;
		std::unique_ptr<fangEngine::animation::Animator>		m_animator; // ModelRenderに骨の行列を書くため、ModelRenderより先に壊れるように下に置く
		std::unique_ptr<CharacterStateMachine>					m_stateMachine; // Animatorを使うため、Animatorより先に壊れるように下に置く

		// Startでjsonから写す
		CharacterStatus m_status;

		// 動き
		fangEngine::core::Quaternion	m_rotation{};
		bool							m_hasAttackHit = false; // 区間の間は毎フレーム重なるため、当たったらその攻撃では調べない
		float							m_speed              = 0.0f; // 歩き方の速さへ寄せていく、今の移動の速さ
		float							m_speedVelocity      = 0.0f; // SmoothDampが持ち回る、速さの変わる速さ
		float							m_turnAmount         = 0.0f; // ならした曲がりの強さ。-1が左、1が右
		float							m_turnAmountVelocity = 0.0f; // SmoothDampが持ち回る、曲がりの強さの変わる速さ
	};
} // namespace game
