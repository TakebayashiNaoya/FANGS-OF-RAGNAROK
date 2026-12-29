/**
 * @file Application.cpp
 * @brief アプリケーションクラスの実装
 */
#include "Application.h"

#include <chrono>

#include "Core/Log.h"
#include "Core/GameTime.h"

#include "Win32Window.h"
#include "Audio/AudioSystem.h"
#include "Render/Debug/DebugOverlay.h"


namespace fangEngine
{
	namespace
	{
		constexpr const wchar_t* WINDOW_CLASS_NAME   = L"FangsOfRagnarok_MainWindow"; // ウィンドウクラス名
		constexpr const wchar_t* WINDOW_TITLE        = L"Fangs of Ragnarok";          // ウィンドウ上部に表示されるタイトル
		constexpr int            CLIENT_WIDTH        = 1280;                          // 起動したときの描く領域の幅(実ピクセル)
		constexpr int            CLIENT_HEIGHT       = 720;                           // 起動したときの描く領域の高さ(実ピクセル)

		constexpr float MAX_DELTA_TIME = 1.0f / 30.0f;

		/**
		 * @brief WM_DESTROYの場合はループを抜ける指示を出し、それ以外の場合はWindowsの既定の処理に任せる
		 * Alt+Enterで鳴る警告音だけは、WM_MENUCHARで止める。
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
			case WM_MENUCHAR:
				return MAKELRESULT(0, MNC_CLOSE);
			default:
				return DefWindowProcW(window, message, wParam, lParam);
			}
		}
	}


	Application::~Application()
	{
		// DebugOverlayとモデルが捨てるものを、GPUが読み終えるのを待つ
		m_renderContext.WaitForGpu();

		audio::AudioSystem::DeleteInstance();
		core::GameTime::DeleteInstance();
	}


	void Application::Initialize()
	{
		core::GameTime::CreateInstance(m_memory);
		audio::AudioSystem::CreateInstance(m_memory);

		// ウィンドウを作る
		m_window = CreateMainWindow();

		// RenderContextを作る
		m_renderContext.Initialize(m_window);

		// シーンの光を作る
		m_sceneLight.directionLight.direction = core::Normalize(core::Vector3(0.0f, -1.0f, 0.0f));
		m_sceneLight.directionLight.color     = core::Vector3(1.0f, 1.0f, 1.0f);
		m_sceneLight.ambientColor             = core::Vector3(0.2f, 0.2f, 0.2f);

		// 描画のパスを作る
		m_renderingEngine.Initialize(m_window, m_renderContext);
		render::DebugOverlay& debugOverlay = m_renderingEngine.GetDebugOverlay();
		debugOverlay.AddSlotView("RenderScene", m_renderScene.GetRenderObjects().GetIds());
		debugOverlay.AddSlotView("RenderScene BoneMatrices", m_renderScene.GetBoneMatrices().GetIds());
		debugOverlay.AddSlotView("AnimationSystem", m_animationSystem.GetAnimators().GetIds());
		debugOverlay.AddSlotView("GameObject", m_gameObjectManager.GetObjectIds());

		// InputManagerを作る
		m_inputManager.Initialize(m_window, m_memory);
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
				if (IsAltEnterPressed(message)) {
					ToggleBorderlessFullscreen(m_window, m_windowedPlacement);
				}
				m_inputManager.HandleMessage(message);
				TranslateMessage(&message);
				DispatchMessageW(&message);
			}

			// ウィンドウが閉じられた場合はループを抜ける
			if (running == false) break;

			// 最小化している間は描く領域が0になるため、更新も描画もせず次のメッセージを待つ
			RECT clientRectangle{};
			GetClientRect(m_window, &clientRectangle);
			const UINT clientWidth  = static_cast<UINT>(clientRectangle.right - clientRectangle.left);
			const UINT clientHeight = static_cast<UINT>(clientRectangle.bottom - clientRectangle.top);
			if (clientWidth == 0 || clientHeight == 0) {
				WaitMessage();
				continue;
			}

			// 大きさが変わっていたらバックバッファとGバッファを作り直し、カメラの縦横比もそろえる
			m_renderContext.SetBackBufferSize(clientWidth, clientHeight);
			m_renderingEngine.SetGBufferSize(m_renderContext, clientWidth, clientHeight);
			m_mainView.SetAspectRatio(static_cast<float>(clientWidth) / clientHeight);

			// 時間の更新処理
			auto currentFrameTime = std::chrono::steady_clock::now();
			float deltaTime = std::chrono::duration<float>(currentFrameTime - previousFrameTime).count();
			if (deltaTime > MAX_DELTA_TIME) {
				deltaTime = MAX_DELTA_TIME;
			}
			previousFrameTime = currentFrameTime;
			core::GameTime::GetInstance().SetDeltaTime(deltaTime);

			// 入力の更新。フレームの中で値が変わらないよう、ゲームオブジェクトより先に1回だけ読む
			m_inputManager.SetRelativeMouseMode(m_renderingEngine.GetDebugOverlay().IsUsingMouse() == false);
			m_inputManager.Update();

			// シーンの更新。レベルを読む・捨てるのはここだけのため、物の更新より前に置く
			m_sceneManager.Update();

			// ゲームオブジェクトの更新
			m_gameObjectManager.StartPendingObjects();
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_PreUpdate);
			m_animationSystem.Advance(deltaTime);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_Gameplay);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_ParallelGameplay);
			m_physicsWorld.StepFixed(deltaTime);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_PostPhysics);
			m_animationSystem.Evaluate();
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_PostAnimation);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_Camera);
			m_gameObjectManager.Update(gameObject::EnUpdateGroup::enUpdateGroup_Late);

			// UIの更新。ゲームオブジェクトが押し込んだ値をこのフレームに描くため、全グループの後に置く
			m_uiContext.Update(m_renderContext.GetBackBufferWidth(), m_renderContext.GetBackBufferHeight());

			// 破棄予約したオブジェクトが描画されないように、描画前に破棄する
			m_gameObjectManager.DestroyRequestedObjects();

			// 当たり判定の形を線で積む。CPUの配列に積むだけのため、描画の開始より前に置ける
			m_physicsWorld.DrawDebug(m_renderingEngine.GetDebugLinePass(), m_mainView.GetCamera().position);

			// 描画
			if (m_renderContext.BeginFrame() == false) return false;
			m_renderingEngine.Execute(m_renderContext, m_renderScene, m_mainView, m_sceneLight, m_uiContext.GetDrawList());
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
			core::Fatal(L"ウィンドウクラスの登録に失敗しました。");
		}

		HWND window = CreateWindowExW(
			0,
			WINDOW_CLASS_NAME,
			WINDOW_TITLE,
			WS_OVERLAPPEDWINDOW,
			CW_USEDEFAULT,
			CW_USEDEFAULT,
			CW_USEDEFAULT,
			CW_USEDEFAULT,
			nullptr,
			nullptr,
			instance,
			nullptr
		);

		if (window == nullptr) {
			core::Fatal(L"ウィンドウの作成に失敗しました。");
		}

		SetClientSize(window, CLIENT_WIDTH, CLIENT_HEIGHT);
		ShowWindow(window, SW_SHOW);

		return window;
	}
} // namespace fangEngine
