/**
 * @file Collider.cpp
 * @brief 当たり判定を1つ持つクラスの実装
 */
#include "Collider.h"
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
		// 動かない本体は起こしても動かないため、起こさずに置き直す
		m_impl->physicsSystem.GetBodyInterface().SetPosition(m_impl->body, ToJoltVector(position), JPH::EActivation::DontActivate);
	}


	core::Vector3 Collider::GetPosition() const
	{
		return ToVector3(m_impl->physicsSystem.GetBodyInterface().GetPosition(m_impl->body));
	}
} // namespace fangEngine::physics
