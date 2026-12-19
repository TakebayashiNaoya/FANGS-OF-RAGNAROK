/**
 * @file LevelManager.cpp
 * @brief .level.jsonからゲームオブジェクトを作り、まとめて捨てるクラスの実装
 */
#include "LevelManager.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <optional>
#include <utility>
#include "Core/Log.h"
#include "GameObject/GameObjectManager.h"
#include "GameObject/GameObjectRegistry.h"
#include "LevelJson.h"


namespace fangEngine::level
{
	LevelManager::LevelManager(core::Memory& memory, gameObject::GameObjectManager& gameObjectManager, const gameObject::GameObjectRegistry& gameObjectRegistry)
		: m_gameObjectManager(gameObjectManager), m_gameObjectRegistry(gameObjectRegistry)
		, m_madeObjects(memory, core::enMemoryCategory_Other, "LevelManager")
	{
	}


	LevelManager::~LevelManager() = default;


	void LevelManager::Update()
	{
		if (m_state != EnState::Loading) return;

		for (MadeObject& made : m_madeObjects) {
			m_gameObjectManager.AddObject(std::move(made.object), made.name);
		}
		m_madeObjects.clear();
		m_state = EnState::Loaded;
	}


	void LevelManager::Load(const std::filesystem::path& path)
	{
		if (m_state != EnState::Unloaded) {
			core::Fatal((L"レベルを読んだまま、次のレベルを読もうとしました: " + path.native()).c_str());
		}
		const auto startTime = std::chrono::steady_clock::now();

		// .level.jsonを読む
		std::ifstream file(path, std::ios::binary);
		if (file.is_open() == false) {
			core::Fatal((L"レベルのファイルを開けませんでした: " + path.native()).c_str());
		}
		const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		const std::optional<LevelJson> levelJson = ParseLevelJson(text);
		if (levelJson.has_value() == false) {
			core::Fatal((L"レベルを読めませんでした: " + path.native()).c_str());
		}
		const auto readTime = std::chrono::steady_clock::now();

		// 並び順に作る。登録はUpdateでする
		for (const LevelJson::Object& object : levelJson->objects) {
			const gameObject::AwakeParameter awakeParameter{ object.position, object.parameters };
			m_madeObjects.push_back(MadeObject{ m_gameObjectRegistry.Create(object.type, m_gameObjectManager, awakeParameter), object.name });
		}
		m_state = EnState::Loading;
		const auto madeTime = std::chrono::steady_clock::now();

		// 非同期にしたときと比べるため、読む時間と作る時間を出す
		wchar_t message[512] = {};
		std::swprintf(
			message, std::size(message), L"レベルを読みました: %ls (読む %.2fms、作る %.2fms)",
			path.c_str(),
			std::chrono::duration<double, std::milli>(readTime - startTime).count(),
			std::chrono::duration<double, std::milli>(madeTime - readTime).count()
		);
		core::LogInfo(message);
	}


	void LevelManager::Unload()
	{
		if (m_state != EnState::Loaded) {
			core::Fatal(L"レベルを読んでいないのに、捨てようとしました。");
		}

		// 消すのはフレームの最後の1か所のまま。ここでは旗を立てるだけ
		m_gameObjectManager.RequestDestroyAll();
		m_state = EnState::Unloaded;
	}
} // namespace fangEngine::level
