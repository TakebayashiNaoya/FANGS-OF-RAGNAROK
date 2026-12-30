/**
 * @file CharacterMover.h
 * @brief カプセルを床と壁に沿って動かすクラス。
 */
#pragma once
#include <memory>
#include <optional>

#include "Core/Math/Vector.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"

#include "Physics/PhysicsWorld.h"


namespace fangEngine::physics
{
	class PhysicsWorld;


	/**
	 * @brief カプセルを床と壁に沿って動かすクラス。作れるのはPhysicsWorldだけ。
	 */
	class CharacterMover : public core::MemoryObject, private core::Noncopyable
	{
		friend class PhysicsWorld;


	public:
		~CharacterMover();

		/**
		 * @brief 移動。
		 */
		void Move(const core::Vector3& desiredVelocity, float deltaTime);
		// 途中の当たりを調べずに置き、落ちる速さを0に戻す。
		void Teleport(const core::Vector3& position);

		/**
		 * @brief 状態の取得。
		 */
		const core::Vector3& GetPosition() const { return m_position; }
		bool IsOnGround() const;
		// 足元の真下にある地面を調べる。
		// 足元から半径ぶん下までに地面がなければ、何も返さない。
		std::optional<HitResult> FindGround() const;
		BodyId GetBody() const;


	private:
		struct Impl;

		CharacterMover(std::unique_ptr<Impl> impl, const core::Vector3& position);

		std::unique_ptr<Impl> m_impl;

		core::Vector3 m_position{};
	};
} // namespace fangEngine::physics
