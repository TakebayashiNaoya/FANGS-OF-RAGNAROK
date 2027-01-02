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

#include "BackBufferTarget.h"
#include "DescriptorHeaps.h"
#include "GpuResource.h"

#include "Render/Debug/CpuProfiler.h"
#include "Render/Debug/GpuProfiler.h"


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


	public:
		RenderContext();
		~RenderContext();


		//=====================================//
		// 大元の関数群（呼ばれる順）
		//=====================================//
		void Initialize(HWND window);

		/** @brief 起動のときだけ使うアップロードの始めと終わり */
		bool BeginUpload();
		bool EndUpload();

		/**
		 * @brief バックバッファを引数の大きさで作り直す
		 * 前のバッファはここで手放すため、呼ぶ側が先にGPUを待つこと。
		 */
		void SetBackBufferSize(UINT width, UINT height);

		/** @brief 1フレームの描画の始めと終わり */
		bool BeginFrame();
		bool EndFrame();

		/** @brief GPUの処理時間を測る区間の始めと終わり */
		inline void BeginGpuSection(EnGpuSection section) { m_gpuProfiler.BeginSection(m_commandList.Get(), m_backBufferIndex, section); }
		inline void EndGpuSection(EnGpuSection section) { m_gpuProfiler.EndSection(m_commandList.Get(), m_backBufferIndex, section); }


		//=====================================//
		// 2か所以上から呼ぶ関数群
		//=====================================//
		/** @brief GPUが今の処理を終えるまで待つ */
		bool WaitForGpu();

		/** @brief ビューポートとシザー矩形を、バックバッファの大きさでセットする */
		void SetBackBufferViewport();


		//=====================================//
		// ほかのクラスが使う関数群
		//=====================================//
		/** @brief アップロードが終わるまでバッファを預かる */
		inline void KeepUntilUploaded(GpuResource&& uploadBuffer) { m_uploadBuffers.push_back(std::move(uploadBuffer)); }

		/**
		 * @brief GPUのリソースを作り、その量をGPUのカウンタの種類へ足す
		 * 失敗したときはresourceを変えずに、失敗のHRESULTを返す。
		 */
		HRESULT CreateResource(core::EnMemoryCategory category, D3D12_HEAP_TYPE heapType, const D3D12_RESOURCE_DESC& resourceDesc, D3D12_RESOURCE_STATES initialState, const D3D12_CLEAR_VALUE* clearValue, GpuResource& resource);

		/** @brief GPUのメモリの使用量と予算をDXGIに聞く */
		core::VideoMemory QueryVideoMemory() const;

		inline ID3D12Device* GetDevice() const { return m_device.Get(); }
		inline ID3D12CommandQueue* GetCommandQueue() const { return m_commandQueue.Get(); }
		inline ID3D12GraphicsCommandList* GetCommandList() { return m_commandList.Get(); }
		inline DescriptorHeaps& GetDescriptorHeaps() { return m_descriptorHeaps; }
		inline const DescriptorHeaps& GetDescriptorHeaps() const { return m_descriptorHeaps; }

		/**
		 * @brief 今描いているバックバッファの番号
		 * @details BeginFrameの前だと前のフレームの番号が返るため、BeginFrameの後に呼ぶこと
		 */
		inline UINT GetBackBufferIndex() const { return m_backBufferIndex; }

		/** @brief 今描いているバックバッファ。BeginFrameの後に呼ぶこと */
		inline BackBufferTarget* GetCurrentBackBufferTarget() { return m_currentBackBufferTarget; }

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
		/** @brief GPUの処理時間の、120フレームの平均 */
		inline float GetAverageGpuFrameMilliseconds() const { return m_gpuProfiler.GetAverageFrameMilliseconds(); }
		inline float GetAverageGpuSectionMilliseconds(EnGpuSection section) const { return m_gpuProfiler.GetAverageSectionMilliseconds(section); }


	private:
		//=====================================//
		// Initializeの中だけで呼ぶ関数群
		//=====================================//
		/** @brief デバイスを作る */
		void CreateDevice();
		/** @brief コマンドキューを作る */
		void CreateCommandQueue();
		/** @brief スワップチェーンを作る */
		void CreateSwapChain(HWND window);
		/** @brief コマンドアロケータとリストを作る */
		void CreateCommandAllocatorAndList();
		/** @brief フェンスを作る */
		void CreateFence();


		//=====================================//
		// 2か所以上から呼ぶ関数群
		//=====================================//
		/** @brief スワップチェーンのバッファを取り出し、バックバッファを作る */
		void CreateBackBuffers();
		/** @brief ビューポートとシザー矩形を、描き先の大きさに合わせる */
		void SetViewportAndScissorRectangle(UINT width, UINT height);
		/** @brief 新しい番号を発行してQueueの最後に積む */
		bool SignalFence();
		/** @brief GPUがその番号まで終えるのを待つ */
		bool WaitForFenceValue(UINT64 fenceValue);


	private:
		core::MemoryCounter m_gpuMemoryCounter; // GpuResourceが壊れるときにここから引くため、メンバの中でいちばん後に壊れるように先頭に置く

		Microsoft::WRL::ComPtr<ID3D12Device>       m_device;
		Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_commandQueue;
		Microsoft::WRL::ComPtr<IDXGISwapChain3>    m_swapChain;
		Microsoft::WRL::ComPtr<IDXGIAdapter3>      m_adapter; // GPUのメモリの量を聞くため、デバイスと同じGPUを持つ

		DescriptorHeaps m_descriptorHeaps; // RTV・DSV・SRVのヒープと、枠の番号の表を持つ

		BackBufferTarget  m_backBufferTargets[RENDER_TARGET_COUNT];
		UINT              m_backBufferIndex         = 0;       // 現在描画中のバッファのインデックス
		BackBufferTarget* m_currentBackBufferTarget = nullptr; // 現在描画中のバッファ。BeginFrameで番号と一緒に替える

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
	};
} // namespace fangEngine::render
