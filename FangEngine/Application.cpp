/**
 * @file Application.cpp
 * @brief アプリケーションクラスの実装
 */
#include "Application.h"
#include <chrono>
#include "Core/Log.h"
#include "Core/GameTime.h"
#include "Physics/PhysicsWorld.h"
#include "Render/RenderScene.h"
#include "Resource/ResourceManager.h"


namespace fangEngine
{
	namespace
	{
		constexpr const wchar_t* WINDOW_CLASS_NAME   = L"FangsOfRagnarok_MainWindow"; // ウィンドウクラス名
		constexpr const wchar_t* WINDOW_TITLE        = L"Fangs of Ragnarok";          // ウィンドウ上部に表示されるタイトル
		constexpr int            WINDOW_WIDTH        = 800;
		constexpr int            WINDOW_HEIGHT       = 600;

		constexpr float MAX_DELTA_TIME = 1.0f / 30.0f;

		/**
		 * @brief WM_DESTROYの場合はループを抜ける指示を出し、それ以外の場合はWindowsの既定の処理に任せる
		 * @return WM_DESTROYの場合は0を返し、それ以外の場合はDefWindowProcWの戻り値を返す
		 */
		LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
		{
			// ImGuiが使ったメッセージは、ここで終わりにする
			if (render::DebugOverlay::HandleMessage(window, message, wParam, lParam)) return true;

			switch (message)
			{
			case WM_DESTROY:
				PostQuitMessage(0);
				return 0;
			default:
				return DefWindowProcW(window, message, wParam, lParam);
			}
		}
	}


	Application::~Application()
	{
		// DebugOverlayが捨てるものをGPUが読み終えるのを待つ
		m_renderContext.WaitForGpu();

		// GameObjectが当たりを消すため、世界より先にGameObjectを壊す
		m_gameObjectManager.DestroyAllObjects();
		physics::PhysicsWorld::DestroyInstance();

		// モデルのGPUの物を、RenderContextより先に捨てる
		resource::ResourceManager::GetInstance().Finalize();

		// メモリを解放する
		m_memory.FreeMemory(m_firstBlock);
		m_memory.FreeMemory(m_secondBlock);
	}


	bool Application::Initialize()
	{
		// Memoryの一覧を確認するためにメモリを確保する
		m_firstBlock  = m_memory.MallocMemory(64, "Application");
		m_secondBlock = m_memory.MallocMemory(32, "Application");

		// ウィンドウを作る
		HWND window = CreateMainWindow();
		if (window == nullptr) return false;

		// RenderContextを作る
		if (m_renderContext.Initialize(window) == false) return false;

		// ResourceManagerにRenderContextを渡す
		resource::ResourceManager::GetInstance().Initialize(m_renderContext);

		// ModelPassを作る
		if (m_modelPass.Initialize(m_renderContext.GetDevice()) == false) return false;

		// 当たりの形を描く線を作る
		if (m_debugLineRenderer.Initialize(m_renderContext.GetDevice()) == false) return false;

		// 画面の縦横比をカメラに伝える
		m_mainView.SetAspectRatio(static_cast<float>(WINDOW_WIDTH) / WINDOW_HEIGHT);

		// シーンの光を作る
		m_sceneLight.directionLight.direction = core::Normalize(core::Vector3(0.0f, -1.0f, 0.0f));
		m_sceneLight.directionLight.color     = core::Vector3(1.0f, 1.0f, 1.0f);
		m_sceneLight.ambientColor             = core::Vector3(0.2f, 0.2f, 0.2f);

		// DebugOverlayを作る
		if (m_debugOverlay.Initialize(window, m_renderContext) == false) return false;

		// InputManagerを作る
		if (m_inputManager.Initialize(window) == false) return false;

		// PhysicsWorldを作る
		physics::PhysicsWorld::CreateInstance();
		if (physics::PhysicsWorld::GetInstance().Initialize() == false) return false;

		return true;
	}


	bool Application::Run()
	{
		MSG message{};
		auto previousFrameTime = std::chrono::steady_clock::now();
		bool running = true;
		while (running)
		{
			while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
			{
				if (message.message == WM_QUIT) {
					running = false;
					break;
				}
				m_inputManager.HandleMessage(message);
				TranslateMessage(&message);
				DispatchMessageW(&message);
			}

			// ウィンドウが閉じられた場合はループを抜ける
			if (running == false) break;

			// 時間の更新処理
			auto currentFrameTime = std::chrono::steady_clock::now();
			float deltaTime = std::chrono::duration<float>(currentFrameTime - previousFrameTime).count();
			if (deltaTime > MAX_DELTA_TIME) {
				deltaTime = MAX_DELTA_TIME;
			}
			previousFrameTime = currentFrameTime;
			core::GameTime::GetInstance().SetDeltaTime(deltaTime);

			// 入力の更新。フレームの中で値が変わらないよう、ゲームオブジェクトより先に1回だけ読む
			m_inputManager.SetRelativeMouseMode(m_debugOverlay.IsUsingMouse() == false);
			m_inputManager.Update();

			// ゲームオブジェクトの更新
			m_gameObjectManager.StartPendingObjects();
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_PreUpdate);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_Gameplay);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_ParallelGameplay);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_PostPhysics);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_PostAnimation);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_Camera);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_Late);

			// 破棄予約したオブジェクトが描画されないように、描画前に破棄する
			m_gameObjectManager.DestroyRequestedObjects();

			// 描画の開始
			if (m_renderContext.BeginFrame() == false) return false;
			// モデルの描画
			m_modelPass.Render(
				m_renderContext.GetCommandList(),
				m_renderContext.GetShaderResourceViewDescriptorHeap(),
				m_renderContext.GetBackBufferIndex(),
				render::RenderScene::GetInstance(),
				m_mainView.GetViewProjection(),
				m_sceneLight
			);
			// 当たりの形の描画
			physics::PhysicsWorld::GetInstance().DrawDebug(m_debugLineRenderer);
			m_debugLineRenderer.Render(
				m_renderContext.GetCommandList(),
				m_renderContext.GetBackBufferIndex(),
				m_mainView.GetViewProjection()
			);
			// デバッグ情報の描画
			m_debugOverlay.Render(
				m_renderContext.GetCommandList(),
				m_renderContext.GetCpuFrameMilliseconds(),
				m_renderContext.GetGpuFrameMilliseconds(),
				m_memory
			);
			// 描画の終了
			if (m_renderContext.EndFrame() == false) return false;
		}

		return true;
	}


	HWND Application::CreateMainWindow()
	{
		HINSTANCE instance = GetModuleHandleW(nullptr);
		WNDCLASSEXW windowClass{};
		windowClass.cbSize        = sizeof(WNDCLASSEXW);
		windowClass.lpfnWndProc   = WindowProcedure;
		windowClass.hInstance     = instance;
		windowClass.lpszClassName = WINDOW_CLASS_NAME;
		ATOM atom = RegisterClassExW(&windowClass);

		if (atom == 0) {
			core::LogError(L"ウィンドウクラスの登録に失敗しました。");
			return nullptr;
		}

		HWND window = CreateWindowExW(
			0,
			WINDOW_CLASS_NAME,
			WINDOW_TITLE,
			WS_OVERLAPPEDWINDOW,
			CW_USEDEFAULT,
			CW_USEDEFAULT,
			WINDOW_WIDTH,
			WINDOW_HEIGHT,
			nullptr,
			nullptr,
			instance,
			nullptr
		);

		if (window == nullptr) {
			core::LogError(L"ウィンドウの作成に失敗しました。");
			return nullptr;
		}

		ShowWindow(window, SW_SHOW);

		return window;
	}
} // namespace fangEngine
