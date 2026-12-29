/**
 * @file Collider.cpp
 * @brief 当たり判定を1つ持つクラスの実装。
 */
#include "Collider.h"

#include <cmath>

#include "Physics/Jolt/PhysicsWorldImpl.h"
#include "Physics/Jolt/JoltShape.h"
#include "Physics/Jolt/JoltQuery.h"

#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>


namespace fangEngine::physics
{
	namespace
	{
		// Joltではメッシュをスイープする側に使えないため、凸の形だけを通す。
		bool IsSweepable(const JPH::Shape& shape)
		{
			if (shape.GetType() != JPH::EShapeType::Convex) {
				core::LogError(L"メッシュの当たり判定はスイープできません。");
				return false;
			}
			return true;
		}
	} // namespace


	struct Collider::Impl
	{
		JPH_OVERRIDE_NEW_DELETE

		JPH::PhysicsSystem&	physicsSystem;
		JPH::BodyID			body;
	};


	Collider::Collider(PhysicsWorld::Impl& world, BodyId body)
		: m_impl(std::make_unique<Impl>(Impl{ world.physicsSystem, ToJoltBodyId(body) }))
	{
	}


	Collider::~Collider()
	{
		JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();
		bodyInterface.RemoveBody(m_impl->body);
		bodyInterface.DestroyBody(m_impl->body);
	}


	BodyId Collider::GetBody() const
	{
		return BodyId{ m_impl->body.GetIndexAndSequenceNumber() };
	}


	void Collider::SetPosition(const core::Vector3& position)
	{
		// Staticは起こしても動かないので、起こさずに位置だけ変える。
		m_impl->physicsSystem.GetBodyInterface().SetPosition(m_impl->body, ToJoltVector(position), JPH::EActivation::DontActivate);
	}


	core::Vector3 Collider::GetPosition() const
	{
		return ToVector3(m_impl->physicsSystem.GetBodyInterface().GetPosition(m_impl->body));
	}


	void Collider::SetPoints(const core::Vector3& pointA, const core::Vector3& pointB)
	{
		JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();
		const JPH::RefConst<JPH::Shape> shape = bodyInterface.GetShape(m_impl->body);
		if (shape->GetSubType() != JPH::EShapeSubType::Capsule) {
			core::LogError(L"両端の点で置き直せるのはカプセルだけです。");
			return;
		}

		// アニメーションの骨から出した2点は計算の誤差で少し伸び縮みするため、1mmまでは同じ長さとみなす。
		constexpr float LENGTH_TOLERANCE = 1.0e-3f;
		const float halfHeight = static_cast<const JPH::CapsuleShape*>(shape.GetPtr())->GetHalfHeightOfCylinder();
		if (std::abs(core::Distance(pointA, pointB) * 0.5f - halfHeight) > LENGTH_TOLERANCE) {
			core::LogError(L"カプセルの両端の点の間は、作ったときと同じ長さにしてください。");
			return;
		}

		const JPH::RMat44 transform = GetCapsuleTransform(pointA, pointB);
		bodyInterface.SetPositionAndRotation(m_impl->body, transform.GetTranslation(), transform.GetQuaternion(), JPH::EActivation::DontActivate);
	}


	std::optional<HitResult> Collider::SweepDistance(const core::Vector3& direction, float maxDistance) const
	{
		const JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();
		const JPH::RefConst<JPH::Shape> shape = bodyInterface.GetShape(m_impl->body);
		if (IsSweepable(*shape) == false) return std::nullopt;

		const std::optional<JPH::Vec3> movement = ToMovement(direction, maxDistance);
		if (movement.has_value() == false) return std::nullopt;

		const std::uint8_t layer = static_cast<std::uint8_t>(bodyInterface.GetObjectLayer(m_impl->body));
		const QueryFilter filter(m_impl->physicsSystem, layer, GetBody());
		return SweepNearest(m_impl->physicsSystem, *shape, bodyInterface.GetCenterOfMassTransform(m_impl->body), *movement, filter);
	}


	std::optional<HitResult> Collider::SweepInfinite(const core::Vector3& direction) const
	{
		return SweepDistance(direction, INFINITE_QUERY_DISTANCE);
	}


	std::optional<HitResult> Collider::SweepBetween(const core::Vector3& end) const
	{
		const core::Vector3 offset = end - GetPosition();
		return SweepDistance(offset, core::Length(offset));
	}


	int Collider::SweepAll(const core::Vector3& direction, float maxDistance, std::span<HitResult> results) const
	{
		const JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();
		const JPH::RefConst<JPH::Shape> shape = bodyInterface.GetShape(m_impl->body);
		if (IsSweepable(*shape) == false) return 0;

		const std::optional<JPH::Vec3> movement = ToMovement(direction, maxDistance);
		if (movement.has_value() == false) return 0;

		const std::uint8_t layer = static_cast<std::uint8_t>(bodyInterface.GetObjectLayer(m_impl->body));
		const QueryFilter filter(m_impl->physicsSystem, layer, GetBody());
		return physics::SweepAll(m_impl->physicsSystem, *shape, bodyInterface.GetCenterOfMassTransform(m_impl->body), *movement, filter, results);
	}


	int Collider::Overlap(std::span<HitResult> results) const
	{
		const JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();
		const std::uint8_t layer = static_cast<std::uint8_t>(bodyInterface.GetObjectLayer(m_impl->body));
		const QueryFilter filter(m_impl->physicsSystem, layer, GetBody());
		return OverlapAll(m_impl->physicsSystem, *bodyInterface.GetShape(m_impl->body), bodyInterface.GetCenterOfMassTransform(m_impl->body), filter, results);
	}
} // namespace fangEngine::physics
