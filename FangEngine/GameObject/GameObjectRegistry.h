/**
 * @file GameObjectRegistry.h
 * @brief 型名から、その型のゲームオブジェクトを作る関数を引く表
 */
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"
#include "IGameObject.h"


namespace fangEngine::gameObject
{
	// 前方宣言
	class GameObjectManager;


	/**
	 * @brief 型名から、その型のゲームオブジェクトを作る関数を引く表
	 * @details .level.jsonの"type"は文字列のため、ゲームが起動のときに型名と作り方を登録しておく。
	 */
	class GameObjectRegistry : private core::Noncopyable
	{
	public:
		// 型ごとに違うコンストラクタの引数は、この関数が持つ
		using Factory = std::function<std::unique_ptr<IGameObject>(const GameObjectManager& manager, const AwakeParameter& awakeParameter)>;

		explicit GameObjectRegistry(core::Memory& memory)
			: m_factories(memory, core::enMemoryCategory_Other, "GameObjectRegistry") {}

		/** @brief 型名と作り方を登録する。同じ型名はFatal */
		void Register(std::string_view typeName, Factory factory);

		/** @brief 型名で引いて1体作り、Awakeまで呼ぶ。登録のない型名はFatal */
		std::unique_ptr<IGameObject> Create(std::string_view typeName, const GameObjectManager& manager, const AwakeParameter& awakeParameter) const;


	private:
		core::Map<std::string, Factory, std::less<>> m_factories;
	};
} // namespace fangEngine::gameObject
