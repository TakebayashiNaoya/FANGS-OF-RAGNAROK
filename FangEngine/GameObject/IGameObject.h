/**
 * @file IGameObject.h
 * @brief ゲームオブジェクトのインターフェース
 */
#pragma once
#include "Core/Noncopyable.h"
#include "UpdateGroup.h"


namespace fangEngine::physics
{
	class PhysicsWorld;
} // namespace fangEngine::physics


namespace fangEngine::gameObject
{
	// 前方宣言
	class GameObjectManager;


	/**
	 * @brief ゲームオブジェクトのインターフェース
	 */
	class IGameObject : private core::Noncopyable
	{
	public:
		virtual ~IGameObject() = default;

		virtual EnUpdateGroup GetUpdateGroup() const { return EnUpdateGroup::enUpdateGroup_Gameplay; }
		bool IsDestroyRequested() const { return m_isDestroyRequested; }


	protected:
		virtual void Awake() {}
		virtual void Start() {}
		virtual void Update() {}
		virtual void OnDestroy() {}

		// Awakeより前に入るが、他のオブジェクトに触るのはStartから
		physics::PhysicsWorld& GetPhysicsWorld() const { return *m_physicsWorld; }


	private:
		physics::PhysicsWorld* m_physicsWorld = nullptr; // GameObjectManagerがAwakeの前に入れる

		bool m_isDestroyRequested = false; // 破棄要求が出ているかどうか

		friend class GameObjectManager; // GameObjectManagerからのみアクセス可能
	};
} // namespace fangEngine::gameObject
