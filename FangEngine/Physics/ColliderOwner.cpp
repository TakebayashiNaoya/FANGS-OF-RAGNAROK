/**
 * @file ColliderOwner.cpp
 * @brief 当たりを1つ持ち、壊れるときに消すクラスの実装
 */
#include "ColliderOwner.h"
#include "Physics/PhysicsWorld.h"


namespace fangEngine::physics
{
	ColliderOwner::~ColliderOwner()
	{
		DestroyCollider();
	}


	void ColliderOwner::Reset(PhysicsWorld& physicsWorld, ColliderId id)
	{
		DestroyCollider();
		m_physicsWorld = &physicsWorld;
		m_id           = id;
	}


	void ColliderOwner::DestroyCollider()
	{
		if (m_physicsWorld == nullptr) return;

		m_physicsWorld->Destroy(m_id);
		m_physicsWorld = nullptr;
		m_id           = ColliderId{};
	}
} // namespace fangEngine::physics
