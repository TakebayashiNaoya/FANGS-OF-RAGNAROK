/**
 * @file Application.h
 * @brief アプリケーションクラス。
 */
#pragma once
#include <Windows.h>
#include "Render/RenderContext.h"
#include "Render/DebugLineRenderer.h"
#include "Render/DebugOverlay.h"
#include "GameObject/GameObjectManager.h"
#include "Input/ActionSet.h"
#include "Input/InputManager.h"
#include "Physics/PhysicsWorld.h"
#include "Core/Memory/Memory.h"
#include "Render/ModelPass.h"
#include "Render/RenderScene.h"
#include "Render/RenderView.h"
#include "Resource/ResourceManager.h"


namespace fangEngine
{
	/**
	 * @brief ウィンドウと各サブシステムを持ち、フレームループを回すクラス
	 */
	class Application
	{
	public:
		~Application();
		bool Initialize();

		/** @brief ウィンドウが閉じられるまでフレームループを回す */
		bool Run();

		gameObject::GameObjectManager& GetGameObjectManager() { return m_gameObjectManager; }
		const input::ActionSet& GetActions() const { return m_inputManager.GetActions(); }
		physics::PhysicsWorld& GetPhysicsWorld() { return m_physicsWorld; }
		resource::ResourceManager& GetResourceManager() { return m_resourceManager; }
		render::RenderView& GetMainView() { return m_mainView; }


	private:
		/** @brief メインウィンドウを作って表示する */
		HWND CreateMainWindow();


	private:
		core::Memory m_memory; // Joltが確保した物を全部返してから壊れるように、いちばん上に置く
		void*        m_firstBlock  = nullptr; // 確認用に確保した64バイトのブロック
		void*        m_secondBlock = nullptr; // 確認用に確保した32バイトのブロック

		render::RenderContext     m_renderContext;
		resource::ResourceManager m_resourceManager{ m_renderContext }; // モデルのGPUの物をRenderContextより先に捨てるため、すぐ下に置く
		render::RenderScene       m_renderScene; // GameObjectのModelRenderが枠を返すため、GameObjectより後に壊れるように上に置く
		render::ModelPass         m_modelPass;
		render::RenderView        m_mainView;
		render::DebugLineRenderer m_debugLineRenderer;

		render::DebugOverlay      m_debugOverlay; // RenderContextのDeviceを使うため、先に壊れるように下に置く

		input::InputManager m_inputManager; // GameObjectがActionSetの参照を持つため、GameObjectより後に壊れるように上に置く
		physics::PhysicsWorld m_physicsWorld{ m_memory }; // GameObjectが世界にボディを置くため、GameObjectより後に壊れるように上に置く。

		gameObject::GameObjectManager m_gameObjectManager{ m_physicsWorld, m_renderScene, m_resourceManager }; // GameObjectが描画関連のものを持つ可能性があるため、描画より先に壊れるようにrenderの下に置く

		render::SceneLight m_sceneLight{}; // シーンの光。シーンの段まで仮に持つ
	};
} // namespace fangEngine
