/**
 * @file Character.h
 * @brief プレイヤーと敵に共通のキャラクター
 */
#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include "Animation/Animator.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "GameObject/IGameObject.h"
#include "Physics/CharacterMover.h"
#include "Render/Scene/ModelRender.h"
#include "CharacterStateMachine.h"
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
		const fangEngine::core::Vector3& GetPosition() const { return m_mover->GetPosition(); }


	protected:
		/**
		 * @param capsuleHeight	半球を含めた全高
		 */
		Character(std::unique_ptr<ICharacterController> controller, const std::filesystem::path& modelFilePath, const std::filesystem::path& animationSetFilePath, std::uint8_t collisionLayer, float capsuleRadius, float capsuleHeight);

		void Start() override;
		void Update() override final;


	private:
		/**
		 * @brief 命令の向きへ、speedに寄せた速さで進む
		 * @details 速さと曲がりのならしはここで持つ。歩き方のステートが替わっても途切れないため。
		 */
		void MoveByCommand(const CharacterCommand& command, float speed);


	private:
		// 作るときに受け取る設定
		std::unique_ptr<ICharacterController>	m_controller;
		std::filesystem::path					m_modelFilePath;
		std::filesystem::path					m_animationSetFilePath;
		std::uint8_t							m_collisionLayer;
		float									m_capsuleRadius;
		float									m_capsuleHeight;

		// Startで作る部品
		std::unique_ptr<fangEngine::physics::CharacterMover>	m_mover;
		std::unique_ptr<fangEngine::render::ModelRender>		m_modelRender;
		std::unique_ptr<fangEngine::animation::Animator>		m_animator; // ModelRenderに骨の行列を書くため、ModelRenderより先に壊れるように下に置く
		std::optional<CharacterStateMachine>					m_stateMachine; // Animatorを使うため、Animatorより先に壊れるように下に置く

		// 動き
		fangEngine::core::Quaternion	m_rotation{};
		float							m_speed              = 0.0f; // 歩き方の速さへ寄せていく、今の移動の速さ
		float							m_speedVelocity      = 0.0f; // SmoothDampが持ち回る、速さの変わる速さ
		float							m_turnAmount         = 0.0f; // ならした曲がりの強さ。-1が左、1が右
		float							m_turnAmountVelocity = 0.0f; // SmoothDampが持ち回る、曲がりの強さの変わる速さ
	};
} // namespace game
