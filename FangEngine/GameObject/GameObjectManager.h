/**
 * @file GameObjectManager.h
 * @brief ゲームオブジェクトを管理するクラス
 */
#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <type_traits>
#include <utility>

#include "Core/Memory/FixedArray.h"
#include "Core/Memory/IdAllocator.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"

#include "IGameObject.h"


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
	/**
	 * @brief ゲームオブジェクトを管理するクラス
	 */
	class GameObjectManager : private core::Noncopyable
	{
	public:
		static constexpr std::uint32_t MAX_OBJECT_COUNT = 1024; // 同時に置けるオブジェクトの数。超えたらFatal

		// 作ったオブジェクトは、ここで受け取った物に所属する
		GameObjectManager(core::Memory& memory, physics::PhysicsWorld& physicsWorld, render::RenderScene& renderScene, const resource::ResourceManager& resourceManager, animation::AnimationSystem& animationSystem)
			: m_memory(memory), m_physicsWorld(physicsWorld), m_renderScene(renderScene), m_resourceManager(resourceManager), m_animationSystem(animationSystem)
			, m_pendingObjects(memory, core::enMemoryCategory_Other, "GameObjectManager")
			, m_objects(MakeObjectGroups(m_pendingObjects.get_allocator(), std::make_index_sequence<enUpdateGroup_Num>()))
			, m_slots(memory, core::enMemoryCategory_Other, "GameObjectManager", MAX_OBJECT_COUNT) {}
		~GameObjectManager();
		void Update(EnUpdateGroup group);

		/** @brief ゲームオブジェクトを作ってAwakeを呼び、番号と世代を付けて待ち列に入れる */
		template <typename T, typename... Args> T* CreateObject(Args&&... args);

		/** @brief 待ち列のオブジェクトのStartを呼び、グループの列に移す */
		void StartPendingObjects();

		/** @brief 破棄を頼む */
		void RequestDestroy(IGameObject* object) { object->m_isDestroyRequested = true; }

		/** @brief 待ち列のものも含め、全部のオブジェクトの破棄を頼む */
		void RequestDestroyAll();

		/** @brief 破棄を頼まれたオブジェクトを消す */
		void DestroyRequestedObjects();

		/** @brief 枠の番号と世代からオブジェクトを引く。壊れていればnullptr */
		IGameObject* ResolveObject(std::uint32_t index, std::uint32_t generation) const;

		const core::IdUsage& GetObjectIds() const { return m_objectIds; }


	private:
		// 枠を使い回しても古い参照を見分けられるよう、世代を残す
		struct ObjectSlot
		{
			IGameObject*  object     = nullptr;
			std::uint32_t generation = 0;
		};

		/** @brief 番号と世代を付けて待ち列に入れる */
		void AddObject(std::unique_ptr<IGameObject> object);

		/** @brief 枠を空け、世代を進める */
		void ReleaseSlot(const IGameObject& object);


	private:
		using ObjectList = core::Vector<std::unique_ptr<IGameObject>>;

		// アロケーターは既定で作れないため、グループの数だけ同じアロケーターで作る
		template <size_t... Groups>
		static std::array<ObjectList, sizeof...(Groups)> MakeObjectGroups(const ObjectList::allocator_type& allocator, std::index_sequence<Groups...>)
		{
			return { ((void)Groups, ObjectList(allocator))... };
		}


	private:
		core::Memory&                    m_memory;
		physics::PhysicsWorld&           m_physicsWorld;
		render::RenderScene&             m_renderScene;
		const resource::ResourceManager& m_resourceManager;
		animation::AnimationSystem&      m_animationSystem;

		ObjectList m_pendingObjects; // 待機中のゲームオブジェクト

		std::array<ObjectList, enUpdateGroup_Num> m_objects; // 更新グループごとのゲームオブジェクト

		core::IdAllocator<MAX_OBJECT_COUNT> m_objectIds;
		core::FixedArray<ObjectSlot>        m_slots;
	};


	template <typename T, typename... Args> T* GameObjectManager::CreateObject(Args&&... args)
	{
		static_assert(std::is_base_of_v<IGameObject, T>, "IGameObjectの派生クラスを指定してください");
		std::unique_ptr<IGameObject> object(new (m_memory, core::enMemoryCategory_Other, "GameObject") T(std::forward<Args>(args)...));
		object->m_physicsWorld = &m_physicsWorld;
		object->m_renderScene = &m_renderScene;
		object->m_resourceManager = &m_resourceManager;
		object->m_animationSystem = &m_animationSystem;
		object->Awake();
		T* ptr = static_cast<T*>(object.get());
		AddObject(std::move(object));
		return ptr;
	}
} // namespace fangEngine::gameObject
