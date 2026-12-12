/**
 * @file Character.h
 * @brief プレイヤーと敵に共通のキャラクター
 */
#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include "Animation/Animator.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "GameObject/IGameObject.h"
#include "Physics/CharacterMover.h"
#include "Render/Scene/ModelRender.h"
#include "ICharacterController.h"


namespace game
{
	/**
	 * @brief プレイヤーと敵に共通のキャラクター
	 */
	class Character : public fangEngine::gameObject::IGameObject
	{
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
		std::unique_ptr<ICharacterController>					m_controller;
		std::filesystem::path									m_modelFilePath;
		std::filesystem::path									m_animationSetFilePath;
		std::uint8_t											m_collisionLayer;
		float													m_capsuleRadius;
		float													m_capsuleHeight;
		std::unique_ptr<fangEngine::physics::CharacterMover>	m_mover;
		std::unique_ptr<fangEngine::render::ModelRender>		m_modelRender;
		std::unique_ptr<fangEngine::animation::Animator>		m_animator; // ModelRenderに骨の行列を書くため、ModelRenderより先に壊れるように下に置く
		fangEngine::core::Quaternion							m_rotation{};
	};
} // namespace game
