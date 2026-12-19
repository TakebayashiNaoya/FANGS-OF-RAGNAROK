/**
 * @file IScene.h
 * @brief シーン(タイトル・戦闘など、ゲームの進行の1区切り)のインターフェース
 */
#pragma once
#include <cassert>
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"


namespace fangEngine::input
{
	class ActionSet;
} // namespace fangEngine::input


namespace fangEngine::level
{
	class LevelManager;
} // namespace fangEngine::level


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
		SceneManager& GetSceneManager() const { return Dereference(m_sceneManager); }
		level::LevelManager& GetLevelManager() const { return Dereference(m_levelManager); }
		ui::UIContext& GetUIContext() const { return Dereference(m_uiContext); }
		const input::ActionSet& GetActions() const { return Dereference(m_actions); }


	private:
		template <typename T>
		static T& Dereference(T* pointer)
		{
			assert(pointer != nullptr);
			return *pointer;
		}


	private:
		SceneManager*           m_sceneManager = nullptr;
		level::LevelManager*    m_levelManager = nullptr;
		ui::UIContext*          m_uiContext    = nullptr;
		const input::ActionSet* m_actions      = nullptr;

		friend class SceneManager; // SceneManagerからのみアクセス可能
	};
} // namespace fangEngine::scene
