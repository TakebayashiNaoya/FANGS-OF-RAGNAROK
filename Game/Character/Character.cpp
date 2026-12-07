/**
 * @file Character.cpp
 * @brief プレイヤーと敵に共通のキャラクターの実装
 */
#include "Character.h"
#include <utility>
#include "Core/GameTime.h"
#include "Core/Math/Math.h"
#include "CharacterCommand.h"


namespace game
{
	using namespace fangEngine;


	namespace
	{
		constexpr float MOVE_SPEED = 5.0f;                           // メートル毎秒
		constexpr float TURN_SPEED = core::DegreesToRadians(720.0f); // ラジアン毎秒
	}


	Character::Character(std::unique_ptr<ICharacterController> controller, const std::filesystem::path& modelFilePath)
		: m_controller(std::move(controller))
		, m_modelFilePath(modelFilePath)
	{
	}


	void Character::Awake()
	{
		m_modelRender.Initialize(m_modelFilePath);
	}


	void Character::Start()
	{
		m_modelRender.SetTransform(m_position, m_rotation);
		m_modelRender.Start();
	}


	void Character::Update()
	{
		const float deltaTime = core::GameTime::GetInstance().GetDeltaTime();

		CharacterCommand command{};
		m_controller->Update(*this, command);

		const core::Vector3 velocity = command.moveDirection * (command.moveAmount * MOVE_SPEED);
		m_position += velocity * deltaTime;

		// 止まったときに向きが戻らないよう、動いているときだけ進む向きへ回す
		if (core::LengthSquared(command.moveDirection) > 0.0f) {
			const core::Quaternion targetRotation = core::Quaternion::LookRotation(command.moveDirection);
			m_rotation = core::RotateTowards(m_rotation, targetRotation, TURN_SPEED * deltaTime);
		}

		m_modelRender.SetTransform(m_position, m_rotation);
	}
} // namespace game
