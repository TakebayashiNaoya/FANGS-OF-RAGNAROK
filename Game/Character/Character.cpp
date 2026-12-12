/**
 * @file Character.cpp
 * @brief プレイヤーと敵に共通のキャラクターの実装
 */
#include "Character.h"
#include <utility>
#include "Animation/AnimationSystem.h"
#include "Core/GameTime.h"
#include "Core/Math/Math.h"
#include "Physics/PhysicsWorld.h"
#include "Render/Scene/RenderScene.h"
#include "Resource/Animation/AnimationSet.h"
#include "Resource/Model/Model.h"
#include "Resource/ResourceManager.h"
#include "CharacterCommand.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr float MOVE_SPEED = 5.0f;                           // メートル毎秒
		constexpr float TURN_SPEED = core::DegreesToRadians(720.0f); // ラジアン毎秒
	}


	Character::Character(std::unique_ptr<ICharacterController> controller, const std::filesystem::path& modelFilePath, const std::filesystem::path& animationSetFilePath, std::uint8_t collisionLayer, float capsuleRadius, float capsuleHeight)
		: m_controller(std::move(controller))
		, m_modelFilePath(modelFilePath)
		, m_animationSetFilePath(animationSetFilePath)
		, m_collisionLayer(collisionLayer)
		, m_capsuleRadius(capsuleRadius)
		, m_capsuleHeight(capsuleHeight)
	{
	}


	void Character::Start()
	{
		m_mover = GetPhysicsWorld().CreateCharacterMover(m_collisionLayer, this, m_capsuleRadius, m_capsuleHeight, core::Vector3::ZERO);

		const resource::Model& model = GetResourceManager().Get(m_modelFilePath);
		m_modelRender = GetRenderScene().CreateModelRender(model, m_mover->GetPosition(), m_rotation);

		const resource::AnimationSet& animationSet = GetResourceManager().Get(m_animationSetFilePath);
		m_animator = GetAnimationSystem().CreateAnimator(animationSet, model, *m_modelRender);

		m_animator->Play(animationSet.GetStateId("Locomotion"), 0.0f);
	}


	void Character::Update()
	{
		const float deltaTime = core::GameTime::GetInstance().GetDeltaTime();

		CharacterCommand command{};
		m_controller->Update(*this, command);

		const core::Vector3 velocity = command.moveDirection * (command.moveAmount * MOVE_SPEED);
		m_mover->Move(velocity, deltaTime);

		// 止まったときに向きが戻らないよう、動いているときだけ進む向きへ回す
		if (core::LengthSquared(command.moveDirection) > 0.0f) {
			const core::Quaternion targetRotation = core::Quaternion::LookRotation(command.moveDirection);
			m_rotation = core::RotateTowards(m_rotation, targetRotation, TURN_SPEED * deltaTime);
		}

		m_modelRender->SetTransform(m_mover->GetPosition(), m_rotation);
	}
} // namespace game
