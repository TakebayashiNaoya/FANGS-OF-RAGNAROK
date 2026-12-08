/**
 * @file Collider.h
 * @brief PhysicsWorldに置いた当たり判定を1つ持つクラス。
 */
#pragma once
#include <memory>
#include "Core/Noncopyable.h"
#include "Physics/PhysicsWorld.h"


namespace fangEngine::physics
{
	/**
	 * @brief 当たり判定を1つ持つクラス。作れるのはPhysicsWorldだけ。
	 */
	class Collider : private core::Noncopyable
	{
		friend class PhysicsWorld;


	public:
		~Collider();

		BodyId GetBody() const;
		void SetPosition(const core::Vector3& position);
		core::Vector3 GetPosition() const;

		// Joltではメッシュをスイープする側に使えないので、メッシュの当たり判定から呼ばれたら調べずに「当たりなし」を返す。
		std::optional<HitResult> SweepDistance(const core::Vector3& direction, float maxDistance) const;
		std::optional<HitResult> SweepInfinite(const core::Vector3& direction) const;
		std::optional<HitResult> SweepBetween(const core::Vector3& end) const;


	private:
		struct Impl;

		Collider(PhysicsWorld::Impl& world, BodyId body);

		std::unique_ptr<Impl> m_impl;
	};
} // namespace fangEngine::physics
