/**
 * @file GameObjectManager.cpp
 * @brief ゲームオブジェクトを管理するクラスの実装
 */
#include "GameObjectManager.h"
#include <nlohmann/json.hpp>


namespace fangEngine::gameObject
{
	GameObjectManager::~GameObjectManager()
	{
		for (auto& group : m_objects) {
			for (auto& object : group) {
				object->OnDestroy();
			}
		}

		for (auto& object : m_pendingObjects) {
			object->OnDestroy();
		}
	}


	void GameObjectManager::AddObject(std::unique_ptr<IGameObject> object, std::string_view name)
	{
		const std::uint32_t index = m_objectIds.Allocate();
		if (index == decltype(m_objectIds)::INVALID_ID) {
			core::Fatal(L"ゲームオブジェクトの数がMAX_OBJECT_COUNTを超えました。");
		}

		m_slots[index].object = object.get();
		object->m_gameObjectManager = this;
		object->m_index = index;
		object->m_generation = m_slots[index].generation;
		object->m_name = name;
		m_pendingObjects.push_back(std::move(object));
	}


	void GameObjectManager::StartPendingObjects()
	{
		// m_pendingObjectsをそのままループすると、
		// Start()の中でCreateObject()を呼んだ場合にm_pendingObjectsが書き換わってしまうため、
		// コピーしてからループする。
		ObjectList startingObjects(m_pendingObjects.get_allocator());
		startingObjects.swap(m_pendingObjects);

		for (auto& object : startingObjects) {
			if (object->IsDestroyRequested() == false) {
				object->Start();
			}
			m_objects[object->GetUpdateGroup()].push_back(std::move(object));
		}
	}


	void GameObjectManager::Update(EnUpdateGroup group)
	{
		for (auto& object : m_objects[group]) {
			if (object->IsDestroyRequested() == false) {
				object->Update();
			}
		}
	}


	void GameObjectManager::RequestDestroyAll()
	{
		for (auto& object : m_pendingObjects) {
			object->m_isDestroyRequested = true;
		}

		for (auto& objects : m_objects) {
			for (auto& object : objects) {
				object->m_isDestroyRequested = true;
			}
		}
	}


	void GameObjectManager::DestroyRequestedObjects()
	{
		// OnDestroy()の中でCreateObjectが呼ばれることがあるため、m_objectsの中身を直接ループせずに、
		// 破棄するものを別の配列に移してからOnDestroy()を呼ぶ。
		ObjectList destroyObjects(m_pendingObjects.get_allocator());

		// m_pendingObjectsの中で破棄要求が出ているものを探す
		for (auto& object : m_pendingObjects) {
			if (object->IsDestroyRequested()) {
				destroyObjects.push_back(std::move(object));
			}
		}
		std::erase(m_pendingObjects, nullptr);

		// m_objectsの中で破棄要求が出ているものを探す
		for (auto& objects : m_objects) {
			for (auto& object : objects) {
				if (object->IsDestroyRequested()) {
					destroyObjects.push_back(std::move(object));
				}
			}
			std::erase(objects, nullptr);
		}

		// OnDestroyの中で、消える物どうしのObjectRefがnullptrを返すよう、先に枠を空ける
		for (auto& object : destroyObjects) {
			ReleaseSlot(*object);
		}

		// 破棄要求が出ているものをOnDestroy()する
		for (auto& object : destroyObjects) {
			object->OnDestroy();
		}
	}


	IGameObject* GameObjectManager::ResolveObject(std::uint32_t index, std::uint32_t generation) const
	{
		if (index >= MAX_OBJECT_COUNT || m_objectIds.IsAllocated(index) == false) return nullptr;
		if (m_slots[index].generation != generation) return nullptr;
		return m_slots[index].object;
	}


	const nlohmann::json& GameObjectManager::GetEmptyParameters()
	{
		static const nlohmann::json emptyParameters = nlohmann::json::object();
		return emptyParameters;
	}


	IGameObject* GameObjectManager::SearchObjectByName(std::string_view name) const
	{
		// 名前のない物は、名前で指せない
		if (name.empty()) return nullptr;

		for (const auto& objects : m_objects) {
			for (const auto& object : objects) {
				if (object->IsDestroyRequested() == false && object->GetName() == name) return object.get();
			}
		}
		return nullptr;
	}


	void GameObjectManager::ReleaseSlot(const IGameObject& object)
	{
		m_slots[object.m_index].object = nullptr;
		++m_slots[object.m_index].generation;
		m_objectIds.Free(object.m_index);
	}
} // namespace fangEngine::gameObject
