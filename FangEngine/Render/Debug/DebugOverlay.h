/**
 * @file DebugOverlay.h
 * @brief デバッグ用オーバーレイ描画クラス
 */
#pragma once
#include <Windows.h>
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
	class RenderContext;


	/**
	 * @brief デバッグ用オーバーレイ描画クラス
	 */
	class DebugOverlay : private core::Noncopyable
	{
	public:
		static constexpr UINT SHADER_RESOURCE_VIEW_DESCRIPTOR_COUNT = 64; // ImGuiのサンプルと同じ数。今使うのはフォントの分だけ。

		~DebugOverlay();
		/** @param memory 起動したときの、タグを付けていない量を覚え、ImGuiの確保の届け先にする */
		void Initialize(HWND window, RenderContext& renderContext, core::Memory& memory);

		/** @brief メニューバーとメモリの窓を組み立ててコマンドリストに積む */
		void Render(ID3D12GraphicsCommandList* commandList, float cpuFrameMilliseconds, float gpuFrameMilliseconds, const core::Memory& memory, const RenderContext& renderContext);

		/** @brief WindowsのメッセージをImGuiへ渡す */
		static bool HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

		bool IsUsingMouse() const { return m_isUsingMouse; }


	private:
		/** @brief ImGuiが使うSRVのヒープを作る */
		void CreateShaderResourceViewDescriptorHeap(ID3D12Device* device);

		/** @brief ディスクリプタを1つ割り当てる */
		void AllocateDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle);

		/** @brief ディスクリプタを空きに戻す */
		void FreeDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle);


	private:
		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_shaderResourceViewDescriptorHeap;

		core::IdAllocator<SHADER_RESOURCE_VIEW_DESCRIPTOR_COUNT> m_descriptorIds;                     // ディスクリプタの番号
		UINT                                                     m_descriptorHandleIncrementSize = 0; // ディスクリプタ1つ分の大きさ

		size_t m_startupMemorySize = 0; // ImGuiを作る前の、タグを付けていない量

		bool m_initialized  = false; // Initializeが最後まで終わったらtrue
#ifdef FANG_DEBUG_OR_PROFILE
		bool m_isUsingMouse = true; // ImGuiや別のウィンドウを触れるよう、カーソルを出した状態で起動する
#else
		bool m_isUsingMouse = false;
#endif // FANG_DEBUG_OR_PROFILE
	};
} // namespace fangEngine::render
