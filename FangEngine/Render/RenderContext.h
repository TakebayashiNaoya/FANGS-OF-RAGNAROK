/**
 * @file RenderContext.h
 * @brief レンダーコンテキストクラス
 */
#pragma once
#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <dxgi1_6.h>
#include <utility>
#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Memory/Stats/VideoMemory.h"
#include "Render/Debug/CpuProfiler.h"
#include "Render/Debug/GpuProfiler.h"
#include "GpuResource.h"


namespace fangEngine::render
{
	/**
	 * @brief GPUを動かすオブジェクトを持ち、描いて画面に出すクラス
	 */
	class RenderContext : private core::Noncopyable
	{
	public:
		static constexpr int         RENDER_TARGET_COUNT  = 2;
		static constexpr DXGI_FORMAT RENDER_TARGET_FORMAT = DXGI_FORMAT_R8G8B8A8_UNORM;
		static constexpr DXGI_FORMAT DEPTH_STENCIL_FORMAT = DXGI_FORMAT_D32_FLOAT;

		static constexpr UINT SHADER_RESOURCE_VIEW_COUNT = 256; // ディスクリプタヒープのSRVの数。これ以上はSRVを作れない。


	public:
		explicit RenderContext(core::Memory& memory);
		~RenderContext();
		void Initialize(HWND window);

		/** @brief バックバッファと深度バッファを引数の大きさで作り直す */
		void SetBackBufferSize(UINT width, UINT height);

		/** @brief 1フレームの描画の始めと終わり */
		bool BeginFrame();
		bool EndFrame();

		/** @brief GPUが今の処理を終えるまで待つ */
		bool WaitForGpu();


		/** @brief 起動のときだけ使うアップロードの始めと終わり */
		bool BeginUpload();
		bool EndUpload();

		/** @brief アップロードが終わるまでバッファを預かる */
		inline void KeepUntilUploaded(GpuResource&& uploadBuffer) { m_uploadBuffers.push_back(std::move(uploadBuffer)); }

		/** @brief SRVを1つ割り当てる */
		void AllocateShaderResourceView(D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle);

		/**
		 * @brief GPUのリソースを作り、その量をGPUのカウンタの種類へ足す
		 * 失敗したときはresourceを変えずに、失敗のHRESULTを返す。
		 */
		HRESULT CreateResource(core::EnMemoryCategory category, D3D12_HEAP_TYPE heapType, const D3D12_RESOURCE_DESC& resourceDesc, D3D12_RESOURCE_STATES initialState, const D3D12_CLEAR_VALUE* clearValue, GpuResource& resource);


		/** @brief GPUのメモリの使用量と予算をDXGIに聞く */
		core::VideoMemory QueryVideoMemory() const;

		inline ID3D12Device* GetDevice() const { return m_device.Get(); }
		inline ID3D12CommandQueue* GetCommandQueue() const { return m_commandQueue.Get(); }
		inline ID3D12GraphicsCommandList* GetCommandList() const { return m_commandList.Get(); }
		inline ID3D12DescriptorHeap* GetShaderResourceViewDescriptorHeap() const { return m_shaderResourceViewDescriptorHeap.Get(); }

		/**
		 * @brief 今描いているバックバッファの番号
		 * @details BeginFrameの前だと前のフレームの番号が返るため、BeginFrameの後に呼ぶこと
		 */
		inline UINT GetBackBufferIndex() const { return m_backBufferIndex; }

		/** @brief バックバッファの幅 */
		inline float GetBackBufferWidth() const { return m_viewport.Width; }
		/** @brief バックバッファの高さ */
		inline float GetBackBufferHeight() const { return m_viewport.Height; }

		/** @brief GPUのリソースの量を種類ごとに数えたカウンタ */
		inline const core::MemoryCounter& GetGpuMemoryCounter() const { return m_gpuMemoryCounter; }

		/** @brief CPUの処理時間 */
		inline float GetCpuFrameMilliseconds() const { return m_cpuProfiler.GetFrameMilliseconds(); }
		/** @brief GPUの処理時間 */
		inline float GetGpuFrameMilliseconds() const { return m_gpuProfiler.GetFrameMilliseconds(); }
		inline float GetGpuSectionMilliseconds(EnGpuSection section) const { return m_gpuProfiler.GetSectionMilliseconds(section); }

		/** @brief GPUの処理時間を区間ごとに測る */
		inline void BeginGpuSection(EnGpuSection section) { m_gpuProfiler.BeginSection(m_commandList.Get(), m_backBufferIndex, section); }
		inline void EndGpuSection(EnGpuSection section) { m_gpuProfiler.EndSection(m_commandList.Get(), m_backBufferIndex, section); }


	private:
		/** @brief デバイスを作る */
		void CreateDevice();
		/** @brief コマンドキューを作る */
		void CreateCommandQueue();
		/** @brief スワップチェーンを作る */
		void CreateSwapChain(HWND window);
		/** @brief レンダーターゲットビューのディスクリプタヒープを作る */
		void CreateRenderTargetViewDescriptorHeap();
		/** @brief デプスステンシルビューのディスクリプタヒープを作る */
		void CreateDepthStencilViewDescriptorHeap();
		/** @brief レンダーターゲットビューを作る */
		void CreateRenderTargetViews();
		/** @brief デプスステンシルビューを作る */
		void CreateDepthStencilView();
		/** @brief コマンドアロケータとリストを作る */
		void CreateCommandAllocatorAndList();
		/** @brief フェンスを作る */
		void CreateFence();
		/** @brief SRVのディスクリプタヒープを作る */
		void CreateShaderResourceViewDescriptorHeap();


	private:
		/** @brief ResizeBuffersの前に、バックバッファへの参照を手放す */
		void ReleaseSwapChainBuffers();

		/** @brief ビューポートとシザー矩形を、描き先の大きさに合わせる */
		void SetViewportAndScissorRectangle(UINT width, UINT height);


		/** @brief 新しい番号を発行してQueueの最後に積む */
		bool SignalFence();

		/** @brief GPUがその番号まで終えるのを待つ */
		bool WaitForFenceValue(UINT64 fenceValue);

		/** @brief バックバッファの状態を切り替える */
		void TransitionBackBuffer(D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after);


	private:
		core::MemoryCounter m_gpuMemoryCounter; // GpuResourceが壊れるときにここから引くため、メンバの中でいちばん後に壊れるように先頭に置く

		Microsoft::WRL::ComPtr<ID3D12Device>       m_device;
		Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_commandQueue;
		Microsoft::WRL::ComPtr<IDXGISwapChain3>    m_swapChain;
		Microsoft::WRL::ComPtr<IDXGIAdapter3>      m_adapter; // GPUのメモリの量を聞くため、デバイスと同じGPUを持つ

		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_renderTargetViewDescriptorHeap;
		Microsoft::WRL::ComPtr<ID3D12Resource>       m_swapChainBufferResources[RENDER_TARGET_COUNT];
		D3D12_CPU_DESCRIPTOR_HANDLE                  m_renderTargetViewDescriptorHeapHandle{};
		UINT                                         m_descriptorHandleIncrementSize = 0;
		UINT                                         m_backBufferIndex = 0;                           // 現在描画中のバッファのインデックス

		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_depthStencilViewDescriptorHeap;
		GpuResource                                  m_depthStencilBufferResource;

		D3D12_VIEWPORT m_viewport{};         // 描き先のどの範囲に描くか
		D3D12_RECT     m_scissorRectangle{}; // この四角の外は描かない

		Microsoft::WRL::ComPtr<ID3D12CommandAllocator>    m_commandAllocators[RENDER_TARGET_COUNT];
		Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_commandList;

		Microsoft::WRL::ComPtr<ID3D12Fence> m_fence;                                      // GPUが届いた番号を持つ
		UINT64                              m_frameFenceValues[RENDER_TARGET_COUNT] = {}; // Allocatorごとの最後のSignalの値。Resetの前にここまで待つ。
		UINT64                              m_fenceValue = 0;                             // CPUが最後に発行した番号
		HANDLE                              m_fenceEvent = nullptr;                       // 番号に届いたときにCPUを起こす合図

		CpuProfiler m_cpuProfiler; // 待ちを除いたCPUの処理時間を測る
		GpuProfiler m_gpuProfiler; // GPUの処理時間を測る

		core::Vector<GpuResource> m_uploadBuffers; // コピーを終えるまで預かるUPLOADのバッファ

		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_shaderResourceViewDescriptorHeap; // SRV用のディスクリプタヒープ
		UINT m_shaderResourceViewDescriptorHandleIncrementSize = 0;                      // SRV用のディスクリプタヒープの1つ分のサイズ
		UINT m_shaderResourceViewCount = 0;                                              // これまでに配ったSRVの数。
	};
} // namespace fangEngine::render
