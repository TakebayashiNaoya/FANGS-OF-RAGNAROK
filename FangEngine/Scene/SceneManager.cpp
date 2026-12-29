/**
 * @file SceneManager.cpp
 * @brief シーンを予約で切り替えるクラスの実装
 */
#include "SceneManager.h"

#include <string>
#include <typeinfo>

#include "Core/Log.h"


namespace fangEngine::scene
{
	SceneManager::~SceneManager()
	{
		if (m_currentScene != nullptr) {
			m_currentScene->OnExit();
		}
	}


	void SceneManager::Update()
	{
		if (m_currentScene != nullptr) {
			m_currentScene->OnUpdate();
		}
		if (m_nextScene == nullptr) return;

		// OnEnterの中で頼まれた切り替えは、次のUpdateで反映する
		if (m_currentScene != nullptr) {
			m_currentScene->OnExit();
		}
		m_currentScene = std::move(m_nextScene);

		const std::string name = typeid(*m_currentScene).name();
		core::LogInfo((L"シーンを切り替えました: " + std::wstring(name.begin(), name.end())).c_str());

		m_currentScene->OnEnter();
	}
} // namespace fangEngine::scene
