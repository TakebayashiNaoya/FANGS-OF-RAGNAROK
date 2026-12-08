/**
 * @file Collider.cpp
 * @brief 当たり判定を1つ持つクラスの実装。
 */
#include "Collider.h"
#include "Physics/JoltQuery.h"
#include "Physics/PhysicsWorldImpl.h"


namespace fangEngine::physics
{
	struct Collider::Impl
	{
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


	std::optional<HitResult> Collider::SweepDistance(const core::Vector3& direction, float maxDistance) const
	{
		const JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();
		const JPH::RefConst<JPH::Shape> shape = bodyInterface.GetShape(m_impl->body);
		if (shape->GetType() != JPH::EShapeType::Convex) {
			core::LogError(L"メッシュの当たり判定はスイープできません。");
			return std::nullopt;
		}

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
} // namespace fangEngine::physics
