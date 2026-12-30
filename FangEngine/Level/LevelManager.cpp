/**
 * @file LevelManager.cpp
 * @brief .level.jsonを読み、レベルのゲームオブジェクトをまとめて捨てるクラスの実装
 */
#include "LevelManager.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "Core/Log.h"

#include "GameObject/GameObjectManager.h"


namespace fangEngine::level
{
	void LevelManager::Load(const std::filesystem::path& path)
	{
		const auto startTime = std::chrono::steady_clock::now();

		std::ifstream file(path, std::ios::binary);
		if (file.is_open() == false) {
			core::Fatal((L"レベルのファイルを開けませんでした: " + path.native()).c_str());
		}
		const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		m_levelJson = ParseLevelJson(text);
		if (m_levelJson.has_value() == false) {
			core::Fatal((L"レベルを読めませんでした: " + path.native()).c_str());
		}

		// 非同期にしたときと比べるため、読む時間を出す
		wchar_t message[512] = {};
		std::swprintf(message, std::size(message), L"レベルを読みました: %ls (%.2fms)", path.c_str(), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - startTime).count());
		core::LogInfo(message);
	}


	void LevelManager::Unload()
	{
		// シーンはフレームの先頭で動き、消えた物を読む物がいないため、その場で消す
		m_gameObjectManager.RequestDestroyAll();
		m_gameObjectManager.DestroyRequestedObjects();
		m_levelJson.reset();
	}
} // namespace fangEngine::level
