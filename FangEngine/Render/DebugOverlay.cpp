/**
 * @file DebugOverlay.cpp
 * @brief デバッグ用オーバーレイ描画クラスの実装
 */
#include "DebugOverlay.h"
#include <algorithm>
#include "RenderContext.h"
#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx12.h"
#include "Core/Log.h"
#include "Core/Memory/Memory.h"
#include "Core/Memory/ProcessMemory.h"


extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);


namespace fangEngine::render
{
#ifdef FANG_DEBUG_OR_PROFILE

	namespace
	{
		constexpr UINT SHADER_RESOURCE_VIEW_DESCRIPTOR_COUNT = 64; // ImGuiのサンプルと同じ数。今使うのはフォントの分だけ。

		constexpr const char* FONT_PATH = "C:/Windows/Fonts/meiryo.ttc";
		constexpr float       FONT_SIZE = 18.0f;

		constexpr float MILLISECONDS_PER_SECOND = 1000.0f;

		constexpr double BYTES_PER_MEBIBYTE = 1024.0 * 1024.0;
		constexpr double BYTES_PER_GIBIBYTE = 1024.0 * 1024.0 * 1024.0;

		constexpr ImVec2 MEMORY_WINDOW_POSITION = ImVec2(10.0f, 40.0f);
		constexpr float  MEMORY_BAR_WIDTH       = 360.0f;
		constexpr float  MEMORY_BAR_HEIGHT      = 20.0f;
		constexpr ImU32  MEMORY_BAR_BACKGROUND  = IM_COL32(60, 60, 60, 255);
		constexpr ImU32  MEMORY_BAR_USED        = IM_COL32(80, 160, 230, 255);

		/**
		 * @brief UTF-8の文字列をImGuiが受け取る型に変える
		 * @param text UTF-8の文字列
		 * @return ImGuiに渡せる文字列
		 */
		const char* ToImGuiText(const char8_t* text)
		{
			return reinterpret_cast<const char*>(text);
		}


		/**
		 * @brief OSに聞いたメモリの使用量を、上限を全長にした横棒で描く
		 */
		void DrawMemoryWindow()
		{
			const core::ProcessMemory processMemory = core::QueryProcessMemory();

			float usedRatio = 0.0f;
			if (processMemory.limitSize > 0) {
				usedRatio = static_cast<float>(static_cast<double>(processMemory.usedSize) / static_cast<double>(processMemory.limitSize));
				usedRatio = std::min(usedRatio, 1.0f);
			}

			ImGui::SetNextWindowPos(MEMORY_WINDOW_POSITION, ImGuiCond_FirstUseEver);
			if (ImGui::Begin(ToImGuiText(u8"メモリ"), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				ImGui::Text(
					ToImGuiText(u8"使用量 %.1f MiB / 上限 %.1f GiB (%.1f%%)"),
					static_cast<double>(processMemory.usedSize) / BYTES_PER_MEBIBYTE,
					static_cast<double>(processMemory.limitSize) / BYTES_PER_GIBIBYTE,
					usedRatio * 100.0f
				);

				// 横棒は背景を全長で塗り、その上に使用量の割合だけ重ねる
				const ImVec2 barStart = ImGui::GetCursorScreenPos();
				const ImVec2 barEnd   = ImVec2(barStart.x + MEMORY_BAR_WIDTH, barStart.y + MEMORY_BAR_HEIGHT);
				const ImVec2 usedEnd  = ImVec2(barStart.x + MEMORY_BAR_WIDTH * usedRatio, barEnd.y);
				ImDrawList* drawList = ImGui::GetWindowDrawList();
				drawList->AddRectFilled(barStart, barEnd, MEMORY_BAR_BACKGROUND);
				drawList->AddRectFilled(barStart, usedEnd, MEMORY_BAR_USED);
				// 描いた分だけ次の行を下げる
				ImGui::Dummy(ImVec2(MEMORY_BAR_WIDTH, MEMORY_BAR_HEIGHT));
			}
			ImGui::End();
		}
	}


	DebugOverlay::~DebugOverlay()
	{
		// 初期化が終わっていない場合は、動いていないものを終わらせないため何もしない
		if (m_initialized == false) return;

		// 初期化の逆の順に終わらせる
		ImGui_ImplDX12_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
	}


	bool DebugOverlay::Initialize(HWND window, RenderContext& renderContext)
	{
		// ディスクリプタヒープの作成
		if (CreateShaderResourceViewDescriptorHeap(renderContext.GetDevice()) == false) return false;

		// ImGui本体の初期化
		ImGui::CreateContext();
		ImGui::StyleColorsDark();

		// 日本語フォントの読み込み。失敗しても既定のフォントで動かす。
		ImFontConfig fontConfig{};
		fontConfig.Flags |= ImFontFlags_NoLoadError;
		ImGui::GetIO().Fonts->AddFontFromFileTTF(FONT_PATH, FONT_SIZE, &fontConfig);

		// Win32側の初期化
		if (ImGui_ImplWin32_Init(window) == false) {
			core::LogError(L"ImGui_ImplWin32_Initに失敗しました。");
			return false;
		}

		// ImGui_ImplDX12_Initの引数に渡す構造体を作る
		ImGui_ImplDX12_InitInfo initInfo{};
		initInfo.Device               = renderContext.GetDevice();
		initInfo.CommandQueue         = renderContext.GetCommandQueue();
		initInfo.NumFramesInFlight    = RenderContext::RENDER_TARGET_COUNT;
		initInfo.RTVFormat            = RenderContext::RENDER_TARGET_FORMAT;
		initInfo.DSVFormat            = DXGI_FORMAT_UNKNOWN;
		initInfo.SrvDescriptorHeap    = m_shaderResourceViewDescriptorHeap.Get();
		initInfo.UserData             = this;
		initInfo.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle)
			{
				static_cast<DebugOverlay*>(info->UserData)->AllocateDescriptor(cpuHandle, gpuHandle);
			};
		initInfo.SrvDescriptorFreeFn  = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE)
			{
				static_cast<DebugOverlay*>(info->UserData)->FreeDescriptor(cpuHandle);
			};

		// D3D12側の初期化
		if (ImGui_ImplDX12_Init(&initInfo) == false) {
			core::LogError(L"ImGui_ImplDX12_Initに失敗しました。");
			return false;
		}

		// 初期化が最後まで終わったらtrueにする
		m_initialized = true;

		return true;
	}


	void DebugOverlay::Render(ID3D12GraphicsCommandList* commandList, float cpuFrameMilliseconds, float gpuFrameMilliseconds, const core::Memory& memory)
	{
		// ImGuiのフレームを始める
		ImGui_ImplDX12_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		// ImGuiを触るときだけカーソルを出す
		if (ImGui::IsKeyPressed(ImGuiKey_F1, false)) {
			m_isUsingMouse = !m_isUsingMouse;
		}

		// メニューバーの中身を組み立てる
		const float framesPerSecond       = ImGui::GetIO().Framerate;
		const float frameTimeMilliseconds = MILLISECONDS_PER_SECOND / framesPerSecond;
		if (ImGui::BeginMainMenuBar())
		{
			ImGui::Text("FPS: %.1f", framesPerSecond);
			ImGui::Text(ToImGuiText(u8"1フレーム: %.2f ms"), frameTimeMilliseconds);
			ImGui::Text(ToImGuiText(u8"CPU処理: %.2f ms"), cpuFrameMilliseconds);
			ImGui::Text(ToImGuiText(u8"GPU処理: %.2f ms"), gpuFrameMilliseconds);

			if (ImGui::BeginMenu(ToImGuiText(u8"メモリ")))
			{
				ImGui::Text(ToImGuiText(u8"メモリ数: %zu"), memory.GetMemoryCount());
				ImGui::Text(ToImGuiText(u8"メモリサイズ: %zu bytes"), memory.GetTotalMemorySize());
				ImGui::Separator();
				for (const core::Memory::BlockInformation& block : memory.GetRemainingBlocks()) {
					ImGui::Text(ToImGuiText(u8"%p: %zu bytes (%s)"), block.data, block.size, block.tag);
				}
				ImGui::EndMenu();
			}

			ImGui::EndMainMenuBar();
		}

		DrawMemoryWindow();

		// 組み立てた内容を描画データにする
		ImGui::Render();

		// 描画データをコマンドリストに積む
		ID3D12DescriptorHeap* descriptorHeaps[] = { m_shaderResourceViewDescriptorHeap.Get() };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);
		ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
	}


	bool DebugOverlay::HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		return ImGui_ImplWin32_WndProcHandler(window, message, wParam, lParam) != 0;
	}


	bool DebugOverlay::CreateShaderResourceViewDescriptorHeap(ID3D12Device* device)
	{
		// シェーダーリソースビュー用のディスクリプタヒープの作成
		D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc{};
		descriptorHeapDesc.Type           = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		descriptorHeapDesc.NumDescriptors = SHADER_RESOURCE_VIEW_DESCRIPTOR_COUNT;
		descriptorHeapDesc.Flags          = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

		HRESULT result = device->CreateDescriptorHeap(
			&descriptorHeapDesc,
			IID_PPV_ARGS(&m_shaderResourceViewDescriptorHeap)
		);
		if (core::LogIfFailed(result, L"シェーダーリソースビュー用のディスクリプタヒープの作成に失敗しました。")) return false;

		// ディスクリプタの増分サイズを取得
		m_descriptorHandleIncrementSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

		// 空いているディスクリプタの番号を初期化
		m_freeDescriptorIndices.reserve(SHADER_RESOURCE_VIEW_DESCRIPTOR_COUNT);
		for (UINT descriptorIndex = 0; descriptorIndex < SHADER_RESOURCE_VIEW_DESCRIPTOR_COUNT; descriptorIndex++) {
			m_freeDescriptorIndices.push_back(descriptorIndex);
		}

		return true;
	}


	void DebugOverlay::AllocateDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle)
	{
		// 空いている番号を1つ取り出す
		UINT descriptorIndex = m_freeDescriptorIndices.back();
		m_freeDescriptorIndices.pop_back();
		// 番号をCPUとGPUのアドレスに変える
		cpuHandle->ptr = m_shaderResourceViewDescriptorHeap->GetCPUDescriptorHandleForHeapStart().ptr + descriptorIndex * m_descriptorHandleIncrementSize;
		gpuHandle->ptr = m_shaderResourceViewDescriptorHeap->GetGPUDescriptorHandleForHeapStart().ptr + descriptorIndex * m_descriptorHandleIncrementSize;
	}


	void DebugOverlay::FreeDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle)
	{
		// アドレスを番号に戻して一覧へ返す(GPUでも同じ結果(番号)になるためCPUだけでOK)
		UINT descriptorIndex = static_cast<UINT>((cpuHandle.ptr - m_shaderResourceViewDescriptorHeap->GetCPUDescriptorHandleForHeapStart().ptr) / m_descriptorHandleIncrementSize);
		m_freeDescriptorIndices.push_back(descriptorIndex);
	}

#else

	// Releaseビルドではデバッグ用オーバーレイは使わないため、何もしない関数を用意する
	DebugOverlay::~DebugOverlay() {}
	bool DebugOverlay::Initialize(HWND, RenderContext&) { return true; }
	void DebugOverlay::Render(ID3D12GraphicsCommandList*, float, float, const core::Memory&) {}
	bool DebugOverlay::HandleMessage(HWND, UINT, WPARAM, LPARAM) { return false; }

#endif // FANG_DEBUG_OR_PROFILE
} // namespace fangEngine::render
