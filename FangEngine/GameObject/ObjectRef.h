/**
 * @file ObjectRef.h
 * @brief 壊れたかどうかを見分けられる、ゲームオブジェクトへの参照
 */
#pragma once
#include <cstdint>
#include <type_traits>
#include "GameObjectManager.h"
#include "IGameObject.h"


namespace fangEngine::gameObject
{
	/**
	 * @brief 壊れたかどうかを見分けられる、ゲームオブジェクトへの参照
	 * @details 枠の番号と世代を持ち、引くたびにGameObjectManagerへ聞く。相手が壊れた後はnullptrを返す。
	 */
	template <typename T>
	class ObjectRef
	{
		static_assert(std::is_base_of_v<IGameObject, T>, "IGameObjectの派生クラスを指定してください");


	public:
		ObjectRef() = default;

		/** @brief 登録済みのオブジェクトから作る */
		ObjectRef(T& object)
			: m_gameObjectManager(object.m_gameObjectManager), m_index(object.m_index), m_generation(object.m_generation)
		{
			assert(m_gameObjectManager != nullptr);
		}

		/** @brief 相手を返す。壊れた後はnullptr */
		T* Get() const
		{
			if (m_gameObjectManager == nullptr) return nullptr;
			return static_cast<T*>(m_gameObjectManager->ResolveObject(m_index, m_generation));
		}

		explicit operator bool() const { return Get() != nullptr; }


	private:
		const GameObjectManager* m_gameObjectManager = nullptr;
		std::uint32_t            m_index             = 0;
		std::uint32_t            m_generation        = 0;
	};
} // namespace fangEngine::gameObject
