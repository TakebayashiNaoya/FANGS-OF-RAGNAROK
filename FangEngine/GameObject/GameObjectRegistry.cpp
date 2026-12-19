/**
 * @file GameObjectRegistry.cpp
 * @brief 型名から、その型のゲームオブジェクトを作る関数を引く表の実装
 */
#include "GameObjectRegistry.h"
#include <utility>
#include "Core/Log.h"


namespace fangEngine::gameObject
{
	void GameObjectRegistry::Register(std::string_view typeName, Factory factory)
	{
		const auto [iterator, isInserted] = m_factories.emplace(std::string(typeName), std::move(factory));
		if (isInserted == false) {
			const std::wstring text = L"同じ型名を2回登録しています: " + std::wstring(typeName.begin(), typeName.end());
			core::Fatal(text.c_str());
		}
	}


	std::unique_ptr<IGameObject> GameObjectRegistry::Create(std::string_view typeName, const GameObjectManager& manager, const AwakeParameter& awakeParameter) const
	{
		const auto found = m_factories.find(typeName);
		if (found == m_factories.end()) {
			const std::wstring text = L"登録していない型名です: " + std::wstring(typeName.begin(), typeName.end());
			core::Fatal(text.c_str());
		}
		return found->second(manager, awakeParameter);
	}
} // namespace fangEngine::gameObject
