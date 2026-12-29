/**
 * @file DebugOverlay.h
 * @brief デバッグ用オーバーレイ描画クラス
 */
#pragma once
#include <Windows.h>
#include <array>
#include <cstddef>
#include <d3d12.h>
#include <wrl/client.h>

#include "Core/Memory/IdAllocator.h"
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	// 前方宣言
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::render
{
	// 前方宣言
	class GBufferDebugPass;
	class RenderContext;


	/**
	 * @brief デバッグ用オーバーレイ描画クラス
	 */
	class DebugOverlay : private core::Noncopyable
	{
	public:
		static constexpr UINT   SHADER_RESOURCE_VIEW_DESCRIPTOR_COUNT = 64; // ImGuiのサンプルと同じ数。今使うのはフォントの分だけ。
		static constexpr size_t MAX_SLOT_VIEW_COUNT                   = 8;

		/** @brief 窓「メモリ」の枠の欄に出す物 */
		struct SlotView
		{
			const char*          name = nullptr;
			const core::IdUsage* ids  = nullptr;
		};

		~DebugOverlay();
		/** @param memory 起動したときの、タグを付けていない量を覚え、ImGuiの確保の届け先にする */
		void Initialize(HWND window, RenderContext& renderContext, core::Memory& memory);

		/** @brief メニューバーとメモリの窓を組み立ててコマンドリストに積む */
		void Render(ID3D12GraphicsCommandList* commandList, float cpuFrameMilliseconds, float gpuFrameMilliseconds, const core::Memory& memory, const RenderContext& renderContext, GBufferDebugPass& gBufferDebugPass);

		/** @brief 窓「メモリ」の枠の欄に、番号の使い方を足す */
		void AddSlotView(const char* name, const core::IdUsage& ids);

		/** @brief WindowsのメッセージをImGuiへ渡す */
		static bool HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

		bool IsUsingMouse() const { return m_isUsingMouse; }

		/** @brief ImGuiのヒープのディスクリプタを1つ割り当てる。ImGuiで見せる絵のSRVにも使う */
		void AllocateDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle);


	private:
		/** @brief ImGuiが使うSRVのヒープを作る */
		void CreateShaderResourceViewDescriptorHeap(ID3D12Device* device);

		/** @brief ディスクリプタを空きに戻す */
		void FreeDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle);


	private:
		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_shaderResourceViewDescriptorHeap;

		core::IdAllocator<SHADER_RESOURCE_VIEW_DESCRIPTOR_COUNT> m_descriptorIds;                     // ディスクリプタの番号
		UINT                                                     m_descriptorHandleIncrementSize = 0; // ディスクリプタ1つ分の大きさ

		std::array<SlotView, MAX_SLOT_VIEW_COUNT> m_slotViews{};
		size_t                                    m_slotViewCount = 0;

		size_t m_startupMemorySize = 0; // ImGuiを作る前の、タグを付けていない量

		bool m_initialized  = false; // Initializeが最後まで終わったらtrue
#ifdef FANG_DEBUG_OR_PROFILE
		bool m_isUsingMouse = true; // ImGuiや別のウィンドウを触れるよう、カーソルを出した状態で起動する
#else
		bool m_isUsingMouse = false;
#endif // FANG_DEBUG_OR_PROFILE
	};
} // namespace fangEngine::render
