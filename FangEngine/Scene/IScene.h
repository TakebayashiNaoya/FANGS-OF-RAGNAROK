/**
 * @file IScene.h
 * @brief シーン(タイトル・戦闘など、ゲームの進行の1区切り)のインターフェース
 */
#pragma once
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"


namespace fangEngine::gameObject
{
	class GameObjectManager;
} // namespace fangEngine::gameObject


namespace fangEngine::input
{
	class ActionSet;
} // namespace fangEngine::input


namespace fangEngine::level
{
	class LevelManager;
} // namespace fangEngine::level


namespace fangEngine::render
{
	class RenderView;
} // namespace fangEngine::render


namespace fangEngine::ui
{
	class UIContext;
} // namespace fangEngine::ui


namespace fangEngine::scene
{
	// 前方宣言
	class SceneManager;


	/**
	 * @brief シーン(タイトル・戦闘など、ゲームの進行の1区切り)のインターフェース
	 * @details 切り替えのたびに作って捨てる。前の回の値が残らないため、OnEnterで戻し忘れない。
	 */
	class IScene : public core::MemoryObject, private core::Noncopyable
	{
	public:
		virtual ~IScene() = default;


	protected:
		// コンストラクタはオブジェクトのUpdateから呼ばれるため値をしまうだけにし、開く・読むはOnEnterでする
		virtual void OnEnter() {}
		virtual void OnUpdate() {}
		virtual void OnExit() {}

		// SceneManagerがOnEnterの前に入れる
		SceneManager& GetSceneManager() const { return *m_sceneManager; }
		gameObject::GameObjectManager& GetGameObjectManager() const { return *m_gameObjectManager; }
		level::LevelManager& GetLevelManager() const { return *m_levelManager; }
		ui::UIContext& GetUIContext() const { return *m_uiContext; }
		const input::ActionSet& GetActions() const { return *m_actions; }
		render::RenderView& GetMainView() const { return *m_mainView; }


	private:
		SceneManager*                  m_sceneManager      = nullptr;
		gameObject::GameObjectManager* m_gameObjectManager = nullptr;
		level::LevelManager*           m_levelManager      = nullptr;
		ui::UIContext*                 m_uiContext         = nullptr;
		const input::ActionSet*        m_actions           = nullptr;
		render::RenderView*            m_mainView          = nullptr;

		friend class SceneManager; // SceneManagerからのみアクセス可能
	};
} // namespace fangEngine::scene
