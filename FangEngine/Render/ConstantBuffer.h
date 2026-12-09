/**
 * @file ConstantBuffer.h
 * @brief 定数バッファを管理するクラス
 */
#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include "Core/Noncopyable.h"
#include "RenderContext.h"


namespace fangEngine::render
{
	/**
	 * @brief 定数バッファを管理するクラス
	 * GPUが読んでいる最中に書かないため、フレームの数だけ持つ
	 */
	class ConstantBuffer : private core::Noncopyable
	{
	public:
		bool Initialize(ID3D12Device* device, UINT size, UINT elementCount = 1);

		/** @brief CPUで作ったデータで書き換える */
		void Copy(UINT frameIndex, const void* data, UINT elementIndex = 0);

		D3D12_GPU_VIRTUAL_ADDRESS GetGpuVirtualAddress(UINT frameIndex, UINT elementIndex = 0) const;

		/** @brief フレームの数だけ持つバッファの合計 */
		inline size_t GetGpuMemorySize() const { return m_gpuMemorySize; }


	private:
		Microsoft::WRL::ComPtr<ID3D12Resource> m_resources[RenderContext::RENDER_TARGET_COUNT]; // バッファ本体

		void* m_mappedData[RenderContext::RENDER_TARGET_COUNT]{}; // Mapで受け取ったCPUの番地

		UINT m_size        = 0; // 呼ぶ側が頼んだ大きさ(写すバイト数)
		UINT m_alignedSize = 0; // 要素1つの大きさ。256バイト単位に切り上げてある

		size_t m_gpuMemorySize = 0;
	};
} // namespace fangEngine::render
