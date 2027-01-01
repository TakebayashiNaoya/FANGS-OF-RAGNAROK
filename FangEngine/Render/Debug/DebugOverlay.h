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
	class RenderContext;


	/**
	 * @brief デバッグ用オーバーレイ描画クラス
	 */
	class DebugOverlay : private core::Noncopyable
	{
	public:
		static constexpr UINT   SRV_DESCRIPTOR_COUNT = 64; // ImGuiのサンプルと同じ数。今使うのはフォントの分だけ。
		static constexpr size_t MAX_SLOT_VIEW_COUNT  = 8;

		/** @brief 窓「メモリ」の枠の欄に出す物 */
		struct SlotView
		{
			const char*          name = nullptr;
			const core::IdUsage* ids  = nullptr;
		};

		~DebugOverlay();
		/** @param memory 窓「メモリ」に出すために覚え、ImGuiの確保の届け先にもする */
		void Initialize(HWND window, RenderContext& renderContext, core::Memory& memory);

		/**
		 * @brief メニューバーとデバッグの窓を、いちばん上に描く
		 * 受け取る物：なし。処理時間はRenderContextから、メモリの量はInitializeで覚えたMemoryから読む
		 * 描き先：outputTarget（今のバックバッファ）
		 * 描き方：ImGuiで窓を組み立て、ImGuiのシェーダーで描く
		 */
		void Render(RenderContext& renderContext);

		/** @brief 窓「メモリ」の枠の欄に、番号の使い方を足す */
		void AddSlotView(const char* name, const core::IdUsage& ids);

		/** @brief WindowsのメッセージをImGuiへ渡す */
		static bool HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

		bool IsUsingMouse() const { return m_isUsingMouse; }


	private:
		/** @brief ImGuiが使うSRVのヒープを作る */
		void CreateSRVDescriptorHeap(ID3D12Device* device);

		/** @brief ディスクリプタを1つ割り当てる */
		void AllocateDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle);

		/** @brief ディスクリプタを空きに戻す */
		void FreeDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle);


	private:
		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_srvDescriptorHeap;

		core::IdAllocator<SRV_DESCRIPTOR_COUNT> m_descriptorIds;                     // ディスクリプタの番号
		UINT                                    m_descriptorHandleIncrementSize = 0; // ディスクリプタ1つ分の大きさ

		std::array<SlotView, MAX_SLOT_VIEW_COUNT> m_slotViews{};
		size_t                                    m_slotViewCount = 0;

		const core::Memory* m_memory            = nullptr; // Renderが窓「メモリ」に出す
		size_t              m_startupMemorySize = 0;       // ImGuiを作る前の、タグを付けていない量

		bool m_initialized  = false; // Initializeが最後まで終わったらtrue
#ifdef FANG_DEBUG_OR_PROFILE
		bool m_isUsingMouse = true; // ImGuiや別のウィンドウを触れるよう、カーソルを出した状態で起動する
#else
		bool m_isUsingMouse = false;
#endif // FANG_DEBUG_OR_PROFILE
	};
} // namespace fangEngine::render
