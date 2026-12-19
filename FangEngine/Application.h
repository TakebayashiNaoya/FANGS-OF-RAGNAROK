/**
 * @file Application.h
 * @brief アプリケーションクラス。
 */
#pragma once
#include <Windows.h>
#include "Animation/AnimationSystem.h"
#include "Render/RenderContext.h"
#include "Render/Debug/DebugLineRenderer.h"
#include "Render/Debug/DebugOverlay.h"
#include "GameObject/GameObjectManager.h"
#include "GameObject/GameObjectRegistry.h"
#include "Input/Action/ActionSet.h"
#include "Input/InputManager.h"
#include "Physics/PhysicsWorld.h"
#include "Core/Memory/Memory.h"
#include "Render/Scene/ModelPass.h"
#include "Render/Scene/RenderScene.h"
#include "Render/Scene/RenderView.h"
#include "Render/UI/UIPass.h"
#include "Level/LevelManager.h"
#include "Resource/ResourceManager.h"
#include "Scene/SceneManager.h"
#include "UI/UIContext.h"


namespace fangEngine
{
	/**
	 * @brief ウィンドウと各サブシステムを持ち、フレームループを回すクラス
	 */
	class Application
	{
	public:
		~Application();
		void Initialize();

		/** @brief ウィンドウが閉じられるまでフレームループを回す */
		bool Run();

		gameObject::GameObjectManager& GetGameObjectManager() { return m_gameObjectManager; }
		gameObject::GameObjectRegistry& GetGameObjectRegistry() { return m_gameObjectRegistry; }
		scene::SceneManager& GetSceneManager() { return m_sceneManager; }
		const input::ActionSet& GetActions() const { return m_inputManager.GetActions(); }
		physics::PhysicsWorld& GetPhysicsWorld() { return m_physicsWorld; }
		resource::ResourceManager& GetResourceManager() { return m_resourceManager; }
		render::RenderView& GetMainView() { return m_mainView; }
		ui::UIContext& GetUIContext() { return m_uiContext; }


	private:
		/** @brief メインウィンドウを作って表示する */
		HWND CreateMainWindow();


	private:
		// 土台
		core::Memory          m_memory; // JoltとImGuiが確保した物を全部返してから壊れるように、いちばん上に置く
		render::RenderContext m_renderContext{ m_memory };

		// アニメーション
		animation::AnimationSystem m_animationSystem{ m_memory }; // 骨格とクリップを読む前にozzの確保をMemoryに通すため、ResourceManagerより上に置く。GameObjectのAnimatorが枠を返すため、GameObjectより後に壊れる

		// 描画
		resource::ResourceManager m_resourceManager{ m_renderContext, m_memory }; // モデルのGPUの物をRenderContextより先に捨てるため、下に置く
		render::RenderScene       m_renderScene{ m_memory }; // GameObjectのModelRenderが枠を返すため、GameObjectより後に壊れるように上に置く
		render::ModelPass         m_modelPass{ m_memory };
		render::UIPass            m_uiPass{ m_memory };
		render::RenderView        m_mainView;
		render::SceneLight        m_sceneLight{}; // シーンの光。シーンの段まで仮に持つ

		// 開発用
		render::DebugLineRenderer m_debugLineRenderer{ m_memory };
		render::DebugOverlay      m_debugOverlay;             // RenderContextのDeviceを使うため、先に壊れるように下に置く

		// 入力と物理
		input::InputManager   m_inputManager; // GameObjectがActionSetの参照を持つため、GameObjectより後に壊れるように上に置く
		physics::PhysicsWorld m_physicsWorld{ m_memory }; // GameObjectが世界にボディを置くため、GameObjectより後に壊れるように上に置く。

		// UI
		ui::UIContext m_uiContext{ m_memory, m_resourceManager }; // GameObjectが画面を引いて値を押し込むため、GameObjectより後に壊れるように上に置く

		// ゲーム
		gameObject::GameObjectManager m_gameObjectManager{ m_memory, m_physicsWorld, m_renderScene, m_resourceManager, m_animationSystem }; // GameObjectが描画関連のものを持つ可能性があるため、描画より先に壊れるようにrenderの下に置く

		// 進行
		gameObject::GameObjectRegistry m_gameObjectRegistry{ m_memory };
		level::LevelManager            m_levelManager{ m_memory, m_gameObjectManager, m_gameObjectRegistry };
		scene::SceneManager            m_sceneManager{ m_memory, m_levelManager, m_uiContext, m_inputManager.GetActions() }; // シーンが画面を閉じてレベルを捨てるため、いちばん先に壊れるよう最後に置く

		// ウィンドウ
		HWND            m_window = nullptr;
		WINDOWPLACEMENT m_windowedPlacement{}; // 全画面から戻るときの位置
	};
} // namespace fangEngine
