/**
 * @file Application.h
 * @brief アプリケーションクラス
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
#include "Render/RenderView.h"


namespace fangEngine
{
	/**
	 * @brief ウィンドウと各サブシステムを持ち、フレームループを回すクラス
	 */
	class Application
	{
	public:
		/**
		 * @brief GPUの処理が終わるのを待ってから破棄する
		 */
		~Application();

		/**
		 * @brief ウィンドウと各サブシステムを作る
		 * @return 全部作成できた場合はtrue、1つでも失敗した場合はfalse
		 */
		bool Initialize();

		/**
		 * @brief ウィンドウが閉じられるまでフレームループを回す
		 * @return 閉じられて抜けた場合はtrue、描画に失敗した場合はfalse
		 */
		bool Run();

		gameObject::GameObjectManager& GetGameObjectManager() { return m_gameObjectManager; }
		const input::ActionSet& GetActions() const { return m_inputManager.GetActions(); }
		render::RenderView& GetMainView() { return m_mainView; }
		physics::PhysicsWorld& GetPhysicsWorld() { return m_physicsWorld; }


	private:
		/**
		 * @brief ウィンドウクラスを登録し、ウィンドウを作って表示する
		 * @return 作ったウィンドウ、失敗したらnullptr
		 */
		HWND CreateMainWindow();


	private:
		render::RenderContext     m_renderContext;
		render::ModelPass         m_modelPass;
		render::RenderView        m_mainView;
		render::DebugLineRenderer m_debugLineRenderer;
		render::DebugOverlay      m_debugOverlay; // RenderContextのDeviceを使うため、先に壊れるように下に置く

		input::InputManager m_inputManager; // GameObjectがActionSetの参照を持つため、GameObjectより後に壊れるように上に置く

		physics::PhysicsWorld m_physicsWorld; // GameObjectが当たりをColliderOwnerで持ち、デストラクタで消すため、GameObjectより後に壊れるように上に置く

		gameObject::GameObjectManager m_gameObjectManager; // GameObjectが描画関連のものを持つ可能性があるため、描画より先に壊れるようにrenderの下に置く

		core::Memory m_memory;
		void*        m_firstBlock  = nullptr; // 確認用に確保した64バイトのブロック
		void*        m_secondBlock = nullptr; // 確認用に確保した32バイトのブロック

		render::SceneLight m_sceneLight{}; // シーンの光。シーンの段まで仮に持つ
	};
} // namespace fangEngine
