/**
 * @file Collider.h
 * @brief PhysicsWorldに置いた当たり判定を1つ持つクラス。
 */
#pragma once
#include <memory>

#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"

#include "Physics/PhysicsWorld.h"


namespace fangEngine::physics
{
	/**
	 * @brief 当たり判定を1つ持つクラス。作れるのはPhysicsWorldだけ。
	 */
	class Collider : public core::MemoryObject, private core::Noncopyable
	{
		friend class PhysicsWorld;


	public:
		~Collider();

		BodyId GetBody() const;
		void SetPosition(const core::Vector3& position);
		core::Vector3 GetPosition() const;
		// カプセルだけ。長さは作ったときと同じにする。
		void SetPoints(const core::Vector3& pointA, const core::Vector3& pointB);

		// Joltではメッシュをスイープする側に使えないので、メッシュの当たり判定から呼ばれたら調べずに「当たりなし」を返す。
		std::optional<HitResult> SweepDistance(const core::Vector3& direction, float maxDistance) const;
		std::optional<HitResult> SweepInfinite(const core::Vector3& direction) const;
		std::optional<HitResult> SweepBetween(const core::Vector3& end) const;
		// 当たったボディごとに一番手前の当たりを1つずつ書き、書いた数を返す。書ききれない分は捨て、順番は決まっていない。
		int SweepAll(const core::Vector3& direction, float maxDistance, std::span<HitResult> results) const;

		// 重なったボディごとに1つずつ書き、書いた数を返す。書ききれない分は捨て、順番は決まっていない。
		int Overlap(std::span<HitResult> results) const;


	private:
		struct Impl;

		Collider(PhysicsWorld::Impl& world, BodyId body);

		std::unique_ptr<Impl> m_impl;
	};
} // namespace fangEngine::physics
