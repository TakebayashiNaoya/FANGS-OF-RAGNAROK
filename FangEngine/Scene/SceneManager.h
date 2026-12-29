/**
 * @file SceneManager.h
 * @brief シーンを予約で切り替えるクラス
 */
#pragma once
#include <memory>
#include <type_traits>
#include <utility>

#include "Core/Memory/Memory.h"
#include "Core/Noncopyable.h"

#include "IScene.h"


namespace fangEngine::scene
{
	/**
	 * @brief シーンを予約で切り替えるクラス
	 * @details 頼まれた切り替えは、今のシーンのOnUpdateの後に反映する。
	 */
	class SceneManager : private core::Noncopyable
	{
	public:
		SceneManager(core::Memory& memory, gameObject::GameObjectManager& gameObjectManager, level::LevelManager& levelManager, ui::UIContext& uiContext, const input::ActionSet& actions, render::RenderView& mainView)
			: m_memory(memory), m_gameObjectManager(gameObjectManager), m_levelManager(levelManager), m_uiContext(uiContext), m_actions(actions), m_mainView(mainView) {}

		/** @brief 今のシーンのOnExitを呼ぶ */
		~SceneManager();

		/** @brief 今のシーンのOnUpdateを呼び、予約があれば切り替える */
		void Update();

		/** @brief 次のシーンを作って予約する。2つ頼むと後の方を採り、先の方はOnEnterを呼ばずに捨てる */
		template <typename T, typename... Args> void RequestChange(Args&&... args);


	private:
		core::Memory&                  m_memory;
		gameObject::GameObjectManager& m_gameObjectManager;
		level::LevelManager&           m_levelManager;
		ui::UIContext&                 m_uiContext;
		const input::ActionSet&        m_actions;
		render::RenderView&            m_mainView;

		std::unique_ptr<IScene> m_currentScene;
		std::unique_ptr<IScene> m_nextScene; // 予約された次のシーン
	};


	template <typename T, typename... Args> void SceneManager::RequestChange(Args&&... args)
	{
		static_assert(std::is_base_of_v<IScene, T>, "ISceneの派生クラスを指定してください");
		std::unique_ptr<IScene> scene(new (m_memory, core::enMemoryCategory_Other, "Scene") T(std::forward<Args>(args)...));
		scene->m_sceneManager = this;
		scene->m_gameObjectManager = &m_gameObjectManager;
		scene->m_levelManager = &m_levelManager;
		scene->m_uiContext = &m_uiContext;
		scene->m_actions = &m_actions;
		scene->m_mainView = &m_mainView;
		m_nextScene = std::move(scene);
	}
} // namespace fangEngine::scene
