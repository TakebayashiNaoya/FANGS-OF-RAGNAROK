/**
 * @file DebugOverlay.cpp
 * @brief デバッグ用オーバーレイ描画クラスの実装
 */
#include "DebugOverlay.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <iterator>
#include <span>

#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx12.h"

#include "Core/Log.h"
#include "Core/Memory/Memory.h"
#include "Core/Memory/Stats/MemoryGraph.h"
#include "Core/Memory/Stats/ProcessMemory.h"
#include "Core/Memory/Stats/RuntimeHeap.h"

#include "Render/RenderContext.h"
#include "ImGuiMemory.h"
#include "Render/Pass/GBufferDebugPass.h"


extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);


namespace fangEngine::render
{
#ifdef FANG_DEBUG_OR_PROFILE

	namespace
	{
		constexpr const char* FONT_PATH = "C:/Windows/Fonts/meiryo.ttc";
		constexpr float       FONT_SIZE = 18.0f;

		constexpr float MILLISECONDS_PER_SECOND = 1000.0f;

		constexpr double BYTES_PER_MEBIBYTE = 1024.0 * 1024.0;
		constexpr double BYTES_PER_GIBIBYTE = 1024.0 * 1024.0 * 1024.0;

		constexpr ImVec2 MEMORY_WINDOW_POSITION    = ImVec2(10.0f, 40.0f);
		constexpr ImVec2 RENDERING_WINDOW_POSITION = ImVec2(420.0f, 40.0f);
		constexpr float  MEMORY_BAR_WIDTH       = 360.0f;
		constexpr float  MEMORY_BAR_HEIGHT      = 20.0f;
		constexpr ImU32  MEMORY_BAR_BACKGROUND  = IM_COL32(60, 60, 60, 255);
		constexpr float  GBUFFER_IMAGE_WIDTH    = 480.0f;

		// EnMemoryCategoryの順に並べた、種類の名前と色。GPUの分は同じ色の暗いほうで塗る
		constexpr const char8_t* CATEGORY_NAMES[] = { u8"アセット", u8"物理", u8"アニメ", u8"描画", u8"音", u8"開発用", u8"その他" };
		constexpr ImU32 CATEGORY_COLORS[] = {
			IM_COL32(80, 160, 230, 255),
			IM_COL32(230, 160, 60, 255),
			IM_COL32(230, 110, 110, 255),
			IM_COL32(110, 200, 110, 255),
			IM_COL32(80, 200, 200, 255),
			IM_COL32(220, 200, 70, 255),
			IM_COL32(200, 110, 200, 255),
		};
		constexpr ImU32 CATEGORY_GPU_COLORS[] = {
			IM_COL32(40, 80, 115, 255),
			IM_COL32(115, 80, 30, 255),
			IM_COL32(115, 55, 55, 255),
			IM_COL32(55, 100, 55, 255),
			IM_COL32(35, 95, 95, 255),
			IM_COL32(110, 100, 35, 255),
			IM_COL32(100, 55, 100, 255),
		};
		static_assert(std::size(CATEGORY_NAMES) == fangEngine::core::enMemoryCategory_Num);
		static_assert(std::size(CATEGORY_COLORS) == fangEngine::core::enMemoryCategory_Num);
		static_assert(std::size(CATEGORY_GPU_COLORS) == fangEngine::core::enMemoryCategory_Num);
		constexpr ImU32 STARTUP_COLOR   = IM_COL32(105, 105, 105, 255);
		constexpr ImU32 UNTRACKED_COLOR = IM_COL32(150, 150, 150, 255);

		// EnGBufferDebugChannelの順に並べた、成分の名前
		constexpr const char8_t* GBUFFER_CHANNEL_NAMES[] = { u8"なし", u8"ベースカラー", u8"法線", u8"metallic", u8"roughness", u8"深度" };
		static_assert(std::size(GBUFFER_CHANNEL_NAMES) == enGBufferDebugChannel_Num);

		/**
		 * @brief UTF-8の文字列をImGuiが受け取る型に変える
		 * @param text UTF-8の文字列
		 * @return ImGuiに渡せる文字列
		 */
		const char* ToImGuiText(const char8_t* text)
		{
			return reinterpret_cast<const char*>(text);
		}


		// 横棒の1区間
		struct BarSegment
		{
			size_t size  = 0;
			ImU32  color = 0;
		};


		// 1本目と2本目: 種類ごとのCPUとGPUの量、最後にCPUの起動時と残り
		std::array<BarSegment, core::enMemoryCategory_Num * 2 + 2> MakeProcessBarSegments(const core::MemoryGraph& graph)
		{
			std::array<BarSegment, core::enMemoryCategory_Num * 2 + 2> segments;
			for (int category = 0; category < core::enMemoryCategory_Num; category++) {
				segments[category * 2]     = { graph.cpuSizes[category], CATEGORY_COLORS[category] };
				segments[category * 2 + 1] = { graph.gpuSizes[category], CATEGORY_GPU_COLORS[category] };
			}
			segments[segments.size() - 2] = { graph.startupSize, STARTUP_COLOR };
			segments.back()               = { graph.untrackedSize, UNTRACKED_COLOR };
			return segments;
		}


		// 3本目: 種類ごとのGPUの量、最後にGPUの残り
		std::array<BarSegment, core::enMemoryCategory_Num + 1> MakeGpuBarSegments(const core::MemoryGraph& graph)
		{
			std::array<BarSegment, core::enMemoryCategory_Num + 1> segments;
			for (int category = 0; category < core::enMemoryCategory_Num; category++) {
				segments[category] = { graph.gpuSizes[category], CATEGORY_GPU_COLORS[category] };
			}
			segments.back() = { graph.gpuUntrackedSize, UNTRACKED_COLOR };
			return segments;
		}


		/**
		 * @brief 区間を左から並べた横棒を描く
		 * @param wholeSize 横棒の全長に当たる量
		 */
		void DrawMemoryBar(std::span<const BarSegment> segments, size_t wholeSize)
		{
			const ImVec2 barStart = ImGui::GetCursorScreenPos();
			ImDrawList*  drawList = ImGui::GetWindowDrawList();
			drawList->AddRectFilled(barStart, ImVec2(barStart.x + MEMORY_BAR_WIDTH, barStart.y + MEMORY_BAR_HEIGHT), MEMORY_BAR_BACKGROUND);

			// 前の区間の終わりから、量の割合の幅だけ塗っていく
			float x = barStart.x;
			auto drawSegment = [&](size_t size, ImU32 color) {
				const float width = MEMORY_BAR_WIDTH * core::GetRatio(size, wholeSize);
				const float endX  = std::min(x + width, barStart.x + MEMORY_BAR_WIDTH);
				drawList->AddRectFilled(ImVec2(x, barStart.y), ImVec2(endX, barStart.y + MEMORY_BAR_HEIGHT), color);
				x = endX;
			};
			for (const BarSegment& segment : segments) {
				drawSegment(segment.size, segment.color);
			}

			// 描いた分だけ次の行を下げる
			ImGui::Dummy(ImVec2(MEMORY_BAR_WIDTH, MEMORY_BAR_HEIGHT));
		}


		/**
		 * @brief 種類ごとの量を「種類 / CPU / GPU」の表で出す
		 */
		void DrawMemoryLegend(const core::MemoryGraph& graph)
		{
			if (ImGui::BeginTable("MemoryLegend", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingFixedFit) == false) return;

			ImGui::TableSetupColumn(ToImGuiText(u8"種類"));
			ImGui::TableSetupColumn("CPU (MiB)");
			ImGui::TableSetupColumn("GPU (MiB)");
			ImGui::TableHeadersRow();
			for (int category = 0; category < core::enMemoryCategory_Num; category++) {
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(CATEGORY_COLORS[category]), "%s", ToImGuiText(CATEGORY_NAMES[category]));
				ImGui::TableNextColumn();
				ImGui::Text("%.2f", static_cast<double>(graph.cpuSizes[category]) / BYTES_PER_MEBIBYTE);
				ImGui::TableNextColumn();
				ImGui::Text("%.2f", static_cast<double>(graph.gpuSizes[category]) / BYTES_PER_MEBIBYTE);
			}
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(STARTUP_COLOR), "%s", ToImGuiText(u8"起動時"));
			ImGui::TableNextColumn();
			ImGui::Text("%.2f", static_cast<double>(graph.startupSize) / BYTES_PER_MEBIBYTE);
			ImGui::TableNextColumn();
			ImGui::TextUnformatted("-");
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(UNTRACKED_COLOR), "%s", ToImGuiText(u8"残り"));
			ImGui::TableNextColumn();
			ImGui::Text("%.2f", static_cast<double>(graph.untrackedSize) / BYTES_PER_MEBIBYTE);
			ImGui::TableNextColumn();
			ImGui::Text("%.2f", static_cast<double>(graph.gpuUntrackedSize) / BYTES_PER_MEBIBYTE);
			ImGui::EndTable();
		}


		/**
		 * @brief メモリの使用量の窓を描く
		 * @details 1本目はOSの上限を全長にする。
		 * 上限に比べて使用量が小さく内訳が見えないため、2本目は使用量とGPUの合計を全長にする。
		 * 3本目はGPUだけを、DXGIが返す予算を全長にして描く。
		 */
		/**
		 * @brief メモリの棒と同じ長さの棒を枠の数で割り、使っている枠を塗る
		 */
		void DrawSlotBar(const core::IdUsage& ids)
		{
			constexpr ImU32 USED_COLOR = IM_COL32(90, 150, 230, 255);

			const ImVec2 barStart = ImGui::GetCursorScreenPos();
			ImDrawList*  drawList = ImGui::GetWindowDrawList();
			drawList->AddRectFilled(barStart, ImVec2(barStart.x + MEMORY_BAR_WIDTH, barStart.y + MEMORY_BAR_HEIGHT), MEMORY_BAR_BACKGROUND);

			const std::uint32_t capacity  = ids.GetCapacity();
			const float         slotWidth = MEMORY_BAR_WIDTH / static_cast<float>(capacity);
			for (std::uint32_t id = 0; id < capacity; ++id) {
				if (ids.IsAllocated(id) == false) continue;

				const float x = barStart.x + slotWidth * static_cast<float>(id);
				drawList->AddRectFilled(ImVec2(x, barStart.y), ImVec2(x + slotWidth, barStart.y + MEMORY_BAR_HEIGHT), USED_COLOR);
			}

			// 描いた分だけ次の行を下げる
			ImGui::Dummy(ImVec2(MEMORY_BAR_WIDTH, MEMORY_BAR_HEIGHT));
		}


		void DrawMemoryWindow(const core::Memory& memory, const RenderContext& renderContext, size_t startupMemorySize, std::span<const DebugOverlay::SlotView> slotViews)
		{
			const core::MemoryGraph graph = core::BuildMemoryGraph(core::QueryProcessMemory(), renderContext.QueryVideoMemory(), memory.GetCounter(), renderContext.GetGpuMemoryCounter(), startupMemorySize);
			const auto processBarSegments = MakeProcessBarSegments(graph);

			ImGui::SetNextWindowPos(MEMORY_WINDOW_POSITION, ImGuiCond_FirstUseEver);
			if (ImGui::Begin(ToImGuiText(u8"メモリ"), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				ImGui::Text(
					ToImGuiText(u8"使用量 %.1f MiB / 上限 %.1f GiB (%.1f%%)"),
					static_cast<double>(graph.usedSize) / BYTES_PER_MEBIBYTE,
					static_cast<double>(graph.limitSize) / BYTES_PER_GIBIBYTE,
					core::GetRatio(graph.usedSize, graph.limitSize) * 100.0f
				);
				DrawMemoryBar(processBarSegments, graph.limitSize);

				ImGui::Text(ToImGuiText(u8"内訳 (使用量 + GPU %.1f MiB)"), static_cast<double>(graph.gpuTotalSize) / BYTES_PER_MEBIBYTE);
				DrawMemoryBar(processBarSegments, graph.usedSize + graph.gpuTotalSize);

				ImGui::Text(
					ToImGuiText(u8"GPU 使用量 %.1f MiB / 予算 %.1f MiB (%.1f%%)"),
					static_cast<double>(graph.gpuUsedSize) / BYTES_PER_MEBIBYTE,
					static_cast<double>(graph.gpuLimitSize) / BYTES_PER_MEBIBYTE,
					core::GetRatio(graph.gpuUsedSize, graph.gpuLimitSize) * 100.0f
				);
				DrawMemoryBar(MakeGpuBarSegments(graph), graph.gpuLimitSize);

				DrawMemoryLegend(graph);

				ImGui::SeparatorText(ToImGuiText(u8"枠"));
				for (const DebugOverlay::SlotView& slotView : slotViews) {
					ImGui::Text(ToImGuiText(u8"%s  %u / %u (最大 %u)"), slotView.name, slotView.ids->GetUsedCount(), slotView.ids->GetCapacity(), slotView.ids->GetPeakCount());
					DrawSlotBar(*slotView.ids);
				}
			}
			ImGui::End();
		}


		void DrawRenderingWindow(const RenderContext& renderContext, GBufferDebugPass& gBufferDebugPass)
		{
			ImGui::SetNextWindowPos(RENDERING_WINDOW_POSITION, ImGuiCond_FirstUseEver);
			if (ImGui::Begin(ToImGuiText(u8"描画"), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				ImGui::SeparatorText(ToImGuiText(u8"区間ごとのGPU処理"));
				ImGui::Text(ToImGuiText(u8"Gバッファ: %.3f ms"), renderContext.GetGpuSectionMilliseconds(enGpuSection_RenderToGBuffer));
				ImGui::Text(ToImGuiText(u8"ライティング: %.3f ms"), renderContext.GetGpuSectionMilliseconds(enGpuSection_DeferredLighting));
				ImGui::Text(ToImGuiText(u8"フォワード: %.3f ms"), renderContext.GetGpuSectionMilliseconds(enGpuSection_ForwardRendering));

				ImGui::SeparatorText(ToImGuiText(u8"ディスクリプタ"));
				ImGui::Text(ToImGuiText(u8"配ったSRV: %u / %u"), renderContext.GetDescriptorHeaps().GetSRVCount(), DescriptorHeaps::SRV_MAX_COUNT);

				ImGui::SeparatorText(ToImGuiText(u8"Gバッファ"));
				const EnGBufferDebugChannel selectedChannel = gBufferDebugPass.GetChannel();
				if (ImGui::BeginCombo(ToImGuiText(u8"成分"), ToImGuiText(GBUFFER_CHANNEL_NAMES[selectedChannel])))
				{
					for (int channel = 0; channel < enGBufferDebugChannel_Num; ++channel) {
						if (ImGui::Selectable(ToImGuiText(GBUFFER_CHANNEL_NAMES[channel]), channel == selectedChannel)) {
							gBufferDebugPass.SetChannel(static_cast<EnGBufferDebugChannel>(channel));
						}
					}
					ImGui::EndCombo();
				}

				// 選んだフレームの絵はまだ描いていないため、描いてある成分があるときだけ出す
				if (gBufferDebugPass.GetDisplayedChannel() != enGBufferDebugChannel_None) {
					const float imageHeight = GBUFFER_IMAGE_WIDTH * renderContext.GetBackBufferHeight() / renderContext.GetBackBufferWidth();
					ImGui::Image(ImTextureRef(static_cast<ImTextureID>(gBufferDebugPass.GetDisplaySRV().ptr)), ImVec2(GBUFFER_IMAGE_WIDTH, imageHeight));
				}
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


	void DebugOverlay::Initialize(HWND window, RenderContext& renderContext, core::Memory& memory)
	{
		// ImGuiが取る前に、OSやドライバが起動で使った量を覚える
		const size_t usedSize    = core::QueryProcessMemory().usedSize;
		const size_t countedSize = memory.GetTotalMemorySize();
		m_startupMemorySize = usedSize > countedSize ? usedSize - countedSize : 0;

		// ディスクリプタヒープの作成
		CreateShaderResourceViewDescriptorHeap(renderContext.GetDevice());

		// ImGui本体の初期化
		RegisterImGuiAllocator(memory);
		ImGui::CreateContext();
		ImGui::StyleColorsDark();

		// 日本語フォントの読み込み。失敗しても既定のフォントで動かす。
		ImFontConfig fontConfig{};
		fontConfig.Flags |= ImFontFlags_NoLoadError;
		ImGui::GetIO().Fonts->AddFontFromFileTTF(FONT_PATH, FONT_SIZE, &fontConfig);

		// Win32側の初期化
		if (ImGui_ImplWin32_Init(window) == false) {
			core::Fatal(L"ImGui_ImplWin32_Initに失敗しました。");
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
			core::Fatal(L"ImGui_ImplDX12_Initに失敗しました。");
		}

		// 初期化が最後まで終わったらtrueにする
		m_initialized = true;
	}


	void DebugOverlay::Render(ID3D12GraphicsCommandList* commandList, float cpuFrameMilliseconds, float gpuFrameMilliseconds, const core::Memory& memory, const RenderContext& renderContext, GBufferDebugPass& gBufferDebugPass)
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
			ImGui::Text(ToImGuiText(u8"解像度: %.0f x %.0f"), renderContext.GetBackBufferWidth(), renderContext.GetBackBufferHeight());
			ImGui::TextDisabled(m_isUsingMouse ? ToImGuiText(u8"F1: カーソルを固定") : ToImGuiText(u8"F1: カーソルを出す"));

			if (ImGui::BeginMenu(ToImGuiText(u8"メモリ")))
			{
				ImGui::Text(ToImGuiText(u8"メモリ数: %zu"), memory.GetMemoryCount());
				ImGui::Text(ToImGuiText(u8"メモリサイズ: %zu bytes"), memory.GetTotalMemorySize());
#ifdef _DEBUG
				const size_t bypassSize = core::CalculateBypassSize(core::QueryRuntimeHeapSize(), memory.GetTotalMemorySize(), memory.GetOverheadSize());
				ImGui::Text(ToImGuiText(u8"素通り: %.2f MiB"), static_cast<double>(bypassSize) / BYTES_PER_MEBIBYTE);
#endif // _DEBUG
				ImGui::Separator();
				if (ImGui::BeginTable("MemoryTags", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingFixedFit))
				{
					ImGui::TableSetupColumn(ToImGuiText(u8"タグ"));
					ImGui::TableSetupColumn(ToImGuiText(u8"個数"));
					ImGui::TableSetupColumn(ToImGuiText(u8"バイト"));
					ImGui::TableHeadersRow();
					for (const core::TagSummary& summary : core::SummarizeByTag(memory.GetRemainingBlocks())) {
						ImGui::TableNextRow();
						ImGui::TableNextColumn();
						ImGui::TextUnformatted(summary.tag);
						ImGui::TableNextColumn();
						ImGui::Text("%zu", summary.count);
						ImGui::TableNextColumn();
						ImGui::Text("%zu", summary.size);
					}
					ImGui::EndTable();
				}
				ImGui::EndMenu();
			}

			ImGui::EndMainMenuBar();
		}

		DrawMemoryWindow(memory, renderContext, m_startupMemorySize, std::span(m_slotViews.data(), m_slotViewCount));
		DrawRenderingWindow(renderContext, gBufferDebugPass);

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


	void DebugOverlay::CreateShaderResourceViewDescriptorHeap(ID3D12Device* device)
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
		core::FatalIfFailed(result, L"シェーダーリソースビュー用のディスクリプタヒープの作成に失敗しました。");

		// ディスクリプタの増分サイズを取得
		m_descriptorHandleIncrementSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

		AddSlotView("ImGui SRV", m_descriptorIds);
	}


	void DebugOverlay::AddSlotView(const char* name, const core::IdUsage& ids)
	{
		assert(m_slotViewCount < MAX_SLOT_VIEW_COUNT);
		m_slotViews[m_slotViewCount] = SlotView{ name, &ids };
		++m_slotViewCount;
	}


	void DebugOverlay::AllocateDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle)
	{
		// 空いている番号を1つ取り出す
		const std::uint32_t descriptorIndex = m_descriptorIds.Allocate();
		if (descriptorIndex == m_descriptorIds.INVALID_ID) {
			core::Fatal(L"ImGuiのディスクリプタが足りません。");
		}
		// 番号をCPUとGPUのアドレスに変える
		cpuHandle->ptr = m_shaderResourceViewDescriptorHeap->GetCPUDescriptorHandleForHeapStart().ptr + descriptorIndex * m_descriptorHandleIncrementSize;
		gpuHandle->ptr = m_shaderResourceViewDescriptorHeap->GetGPUDescriptorHandleForHeapStart().ptr + descriptorIndex * m_descriptorHandleIncrementSize;
	}


	void DebugOverlay::FreeDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle)
	{
		// アドレスを番号に戻して一覧へ返す(GPUでも同じ結果(番号)になるためCPUだけでOK)
		UINT descriptorIndex = static_cast<UINT>((cpuHandle.ptr - m_shaderResourceViewDescriptorHeap->GetCPUDescriptorHandleForHeapStart().ptr) / m_descriptorHandleIncrementSize);
		m_descriptorIds.Free(descriptorIndex);
	}

#else

	// Releaseビルドではデバッグ用オーバーレイは使わないため、何もしない関数を用意する
	DebugOverlay::~DebugOverlay() {}
	void DebugOverlay::Initialize(HWND, RenderContext&, core::Memory&) {}
	void DebugOverlay::Render(ID3D12GraphicsCommandList*, float, float, const core::Memory&, const RenderContext&, GBufferDebugPass&) {}
	void DebugOverlay::AddSlotView(const char*, const core::IdUsage&) {}
	void DebugOverlay::AllocateDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE*, D3D12_GPU_DESCRIPTOR_HANDLE*) {}
	bool DebugOverlay::HandleMessage(HWND, UINT, WPARAM, LPARAM) { return false; }

#endif // FANG_DEBUG_OR_PROFILE
} // namespace fangEngine::render
