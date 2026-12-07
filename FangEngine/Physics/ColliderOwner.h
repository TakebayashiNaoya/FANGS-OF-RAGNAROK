/**
 * @file ColliderOwner.h
 * @brief 当たりを1つ持ち、壊れるときに消すクラス
 */
#pragma once
#include "Core/Noncopyable.h"
#include "Physics/Shape/Collider.h"


namespace fangEngine::physics
{
	class PhysicsWorld;


	/**
	 * @brief 当たりを1つ持ち、壊れるときに消すクラス
	 * @details GameObjectがメンバに持ち、消し忘れた当たりが残らないようにする。
	 * PhysicsWorldはGameObjectより後に壊れるため、デストラクタで消してよい。
	 */
	class ColliderOwner : private core::Noncopyable
	{
	public:
		~ColliderOwner();

		/**
		 * @brief 前に持っていた当たりを消してから、新しい当たりを持つ
		 */
		void Reset(PhysicsWorld& physicsWorld, ColliderId id);

		ColliderId GetId() const { return m_id; }


	private:
		void DestroyCollider();


	private:
		PhysicsWorld* m_physicsWorld = nullptr;
		ColliderId    m_id{};
	};
} // namespace fangEngine::physics
