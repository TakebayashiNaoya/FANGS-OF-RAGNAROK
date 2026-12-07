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


namespace fangEngine::gameObject
{
	/**
	 * @brief ゲームオブジェクトを管理するクラス
	 */
	class GameObjectManager : private core::Noncopyable
	{
	public:
		// 作ったオブジェクトはこの世界に所属する
		explicit GameObjectManager(physics::PhysicsWorld& physicsWorld) : m_physicsWorld(physicsWorld) {}
		~GameObjectManager();

		/**
		 * @brief ゲームオブジェクトを作成する
		 * @tparam T 作成するゲームオブジェクトの型
		 * @tparam Args コンストラクタの引数の型
		 * @param args コンストラクタの引数
		 * @return 作成されたゲームオブジェクトのポインタ
		 */
		template <typename T, typename... Args> T* CreateObject(Args&&... args);

		/**
		 * @brief 待ち列にあるゲームオブジェクトをStart()を呼んでグループの列に移す
		 */
		void StartPendingObjects();

		/**
		 * @brief ゲームオブジェクトを更新する
		 * @param group 更新グループ
		 */
		void Update(EnUpdateGroup group);

		/**
		 * @brief ゲームオブジェクトを破棄依頼を出す
		 * @param object 破棄するゲームオブジェクト
		 */
		void RequestDestroy(IGameObject* object) { object->m_isDestroyRequested = true; }

		/**
		 * @brief 破棄依頼が出ているゲームオブジェクトを破棄する
		 */
		void DestroyRequestedObjects();


	private:
		physics::PhysicsWorld& m_physicsWorld;

		std::vector<std::unique_ptr<IGameObject>> m_pendingObjects; // 待機中のゲームオブジェクト

		std::array<std::vector<std::unique_ptr<IGameObject>>, enUpdateGroup_Num> m_objects; // 更新グループごとのゲームオブジェクト
	};


	template <typename T, typename... Args> T* GameObjectManager::CreateObject(Args&&... args)
	{
		static_assert(std::is_base_of_v<IGameObject, T>, "IGameObjectの派生クラスを指定してください");
		std::unique_ptr<IGameObject> object = std::make_unique<T>(std::forward<Args>(args)...);
		T* ptr = static_cast<T*>(object.get());
		object->m_physicsWorld = &m_physicsWorld;
		object->Awake();
		m_pendingObjects.push_back(std::move(object));
		return ptr;
	}
} // namespace fangEngine::gameObject
