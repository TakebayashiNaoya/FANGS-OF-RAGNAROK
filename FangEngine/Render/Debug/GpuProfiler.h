/**
 * @file GpuProfiler.h
 * @brief GPUの処理時間を計測するクラス
 */
#pragma once
#include <array>
#include <d3d12.h>
#include <wrl/client.h>

#include "Core/Noncopyable.h"

#include "Render/GpuResource.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/**
	 * @brief GPUの処理時間を測る区間
	 */
	enum EnGpuSection
	{
		enGpuSection_RenderToGBuffer,
		enGpuSection_DeferredLighting,
		enGpuSection_ForwardRendering,
		enGpuSection_Num
	};


	/**
	 * @brief GPUの処理時間を計測するクラス
	 */
	class GpuProfiler : private core::Noncopyable
	{
	public:
		void Initialize(RenderContext& renderContext);

		/** @brief 1フレームの計測の始めと終わり */
		void BeginFrame(ID3D12GraphicsCommandList* commandList, UINT frameIndex);
		void EndFrame(ID3D12GraphicsCommandList* commandList, UINT frameIndex);
		/** @brief 区間の計測の始めと終わり */
		void BeginSection(ID3D12GraphicsCommandList* commandList, UINT frameIndex, EnGpuSection section);
		void EndSection(ID3D12GraphicsCommandList* commandList, UINT frameIndex, EnGpuSection section);

		inline float GetFrameMilliseconds() const { return m_frameMilliseconds; }
		inline float GetSectionMilliseconds(EnGpuSection section) const { return m_sectionMilliseconds[section]; }


	private:
		/** @brief GPUが時刻を書くクエリヒープを作る */
		void CreateQueryHeap(ID3D12Device* device);

		/** @brief CPUが時刻を読むバッファを作る */
		void CreateReadbackBuffer(RenderContext& renderContext);

		/** @brief 測った時間を読み出す */
		void ReadFrameMilliseconds(UINT frameIndex);


	private:
		Microsoft::WRL::ComPtr<ID3D12QueryHeap> m_queryHeap;      // GPUが時刻を書く入れ物
		GpuResource                             m_readbackBuffer; // CPUが時刻を読むバッファ

		UINT64 m_timestampFrequency = 0;    // GPUの時計が1秒に進む数
		float  m_frameMilliseconds  = 0.0f; // 直前に読めたフレームのGPU処理の時間

		std::array<float, enGpuSection_Num> m_sectionMilliseconds{}; // 直前に読めたフレームの区間ごとの時間
		std::array<bool, enGpuSection_Num>  m_isSectionWritten{};    // このフレームに区間の時刻を書いたか
	};
} // namespace fangEngine::render
