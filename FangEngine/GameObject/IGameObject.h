/**
 * @file IGameObject.h
 * @brief ゲームオブジェクトのインターフェース
 */
#pragma once
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"
#include "UpdateGroup.h"


namespace fangEngine::animation
{
	class AnimationSystem;
} // namespace fangEngine::animation


namespace fangEngine::physics
{
	class PhysicsWorld;
} // namespace fangEngine::physics


namespace fangEngine::render
{
	class RenderScene;
} // namespace fangEngine::render


namespace fangEngine::resource
{
	class ResourceManager;
} // namespace fangEngine::resource


namespace fangEngine::gameObject
{
	// 前方宣言
	class GameObjectManager;


	/**
	 * @brief ゲームオブジェクトのインターフェース
	 */
	class IGameObject : public core::MemoryObject, private core::Noncopyable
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
		render::RenderScene& GetRenderScene() const { return *m_renderScene; }
		const resource::ResourceManager& GetResourceManager() const { return *m_resourceManager; }
		animation::AnimationSystem& GetAnimationSystem() const { return *m_animationSystem; }


	private:
		// GameObjectManagerがAwakeの前に入れる
		physics::PhysicsWorld*           m_physicsWorld    = nullptr;
		render::RenderScene*             m_renderScene     = nullptr;
		const resource::ResourceManager* m_resourceManager = nullptr;
		animation::AnimationSystem*      m_animationSystem = nullptr;

		bool m_isDestroyRequested = false; // 破棄要求が出ているかどうか

		friend class GameObjectManager; // GameObjectManagerからのみアクセス可能
	};
} // namespace fangEngine::gameObject
