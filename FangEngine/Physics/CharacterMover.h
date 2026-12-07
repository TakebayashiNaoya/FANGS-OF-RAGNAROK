/**
 * @file CharacterMover.h
 * @brief カプセルを床と壁に沿って動かすクラス
 */
#pragma once
#include <memory>
#include "Core/Math/Vector.h"
#include "Physics/PhysicsWorld.h"
#include "Core/Noncopyable.h"


namespace fangEngine::physics
{
	class PhysicsWorld;


	/**
	 * @brief カプセルを床と壁に沿って動かすクラス。作れるのはPhysicsWorldだけ
	 */
	class CharacterMover : private core::Noncopyable
	{
		friend class PhysicsWorld;


	public:
		~CharacterMover();

		/**
		 * @brief 移動
		 */
		void Move(const core::Vector3& desiredVelocity, float deltaTime);

		/**
		 * @brief 状態の取得
		 */
		const core::Vector3& GetPosition() const { return m_position; }
		bool IsOnGround() const;
		BodyId GetBody() const;


	private:
		struct Impl;

		CharacterMover(std::unique_ptr<Impl> impl, const core::Vector3& position);

		std::unique_ptr<Impl> m_impl;

		core::Vector3 m_position{};
	};
} // namespace fangEngine::physics
