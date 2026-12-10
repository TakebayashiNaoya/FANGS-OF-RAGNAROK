/**
 * @file GameObjectManager.h
 * @brief ゲームオブジェクトを管理するクラス
 */
#pragma once
#include <array>
#include <memory>
#include <vector>
#include <type_traits>
#include <utility>
#include "Core/Noncopyable.h"
#include "IGameObject.h"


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
	/**
	 * @brief ゲームオブジェクトを管理するクラス
	 */
	class GameObjectManager : private core::Noncopyable
	{
	public:
		// 作ったオブジェクトは、ここで受け取った物に所属する
		GameObjectManager(core::Memory& memory, physics::PhysicsWorld& physicsWorld, render::RenderScene& renderScene, const resource::ResourceManager& resourceManager)
			: m_memory(memory), m_physicsWorld(physicsWorld), m_renderScene(renderScene), m_resourceManager(resourceManager) {}
		~GameObjectManager();
		void Update(EnUpdateGroup group);

		/** @brief ゲームオブジェクトを作る */
		template <typename T, typename... Args> T* CreateObject(Args&&... args);

		/** @brief 待ち列のオブジェクトのStartを呼び、グループの列に移す */
		void StartPendingObjects();

		/** @brief 破棄を頼む */
		void RequestDestroy(IGameObject* object) { object->m_isDestroyRequested = true; }

		/** @brief 破棄を頼まれたオブジェクトを消す */
		void DestroyRequestedObjects();


	private:
		core::Memory&                    m_memory;
		physics::PhysicsWorld&           m_physicsWorld;
		render::RenderScene&             m_renderScene;
		const resource::ResourceManager& m_resourceManager;

		std::vector<std::unique_ptr<IGameObject>> m_pendingObjects; // 待機中のゲームオブジェクト

		std::array<std::vector<std::unique_ptr<IGameObject>>, enUpdateGroup_Num> m_objects; // 更新グループごとのゲームオブジェクト
	};


	template <typename T, typename... Args> T* GameObjectManager::CreateObject(Args&&... args)
	{
		static_assert(std::is_base_of_v<IGameObject, T>, "IGameObjectの派生クラスを指定してください");
		std::unique_ptr<IGameObject> object(new (m_memory, core::enMemoryCategory_Other, "GameObject") T(std::forward<Args>(args)...));
		T* ptr = static_cast<T*>(object.get());
		object->m_physicsWorld = &m_physicsWorld;
		object->m_renderScene = &m_renderScene;
		object->m_resourceManager = &m_resourceManager;
		object->Awake();
		m_pendingObjects.push_back(std::move(object));
		return ptr;
	}
} // namespace fangEngine::gameObject
