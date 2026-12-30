/**
 * @file ConstantBuffer.h
 * @brief 定数バッファを管理するクラス
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <d3d12.h>

#include "Core/Log.h"
#include "Core/Memory/MemoryCounter.h"
#include "Core/Noncopyable.h"

#include "Render/GpuResource.h"
#include "Render/RenderContext.h"


namespace fangEngine::render
{
	/**
	 * @brief 定数バッファを管理するクラス
	 * GPUが読んでいる最中に書かないため、フレームの数だけ持つ
	 */
	template <typename T>
	class ConstantBuffer : private core::Noncopyable
	{
		// HLSLは16バイトの区切りで値を詰めるため、構造体の大きさも16バイト単位にそろえておく
		static_assert(sizeof(T) % 16 == 0, "定数バッファの構造体は16バイト単位の大きさにする");


	public:
		// 要素1つの大きさ。定数バッファは256バイト単位で置くため切り上げる
		static constexpr UINT ALIGNED_SIZE = (sizeof(T) + D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT - 1) / D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT * D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;


	public:
		void Initialize(RenderContext& renderContext, core::EnMemoryCategory category, UINT elementCount = 1)
		{
			// 定数バッファの設定を作る
			D3D12_RESOURCE_DESC resourceDesc{};
			resourceDesc.Dimension        = D3D12_RESOURCE_DIMENSION_BUFFER;
			resourceDesc.Width            = static_cast<UINT64>(ALIGNED_SIZE) * elementCount;
			resourceDesc.Height           = 1;
			resourceDesc.DepthOrArraySize = 1;
			resourceDesc.MipLevels        = 1;
			resourceDesc.Format           = DXGI_FORMAT_UNKNOWN;
			resourceDesc.SampleDesc.Count = 1;
			resourceDesc.Layout           = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

			// 定数バッファをRENDER_TARGET_COUNT個作る
			for (int bufferIndex = 0; bufferIndex < RenderContext::RENDER_TARGET_COUNT; ++bufferIndex)
			{
				HRESULT createResourceResult = renderContext.CreateResource(category, D3D12_HEAP_TYPE_UPLOAD, resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, m_resources[bufferIndex]);
				core::FatalIfFailed(createResourceResult, L"定数バッファの作成に失敗しました。");

				// Mapしたまま持ち、CPUから書ける番地を覚える
				D3D12_RANGE readRange{};
				HRESULT mapResult = m_resources[bufferIndex].Get()->Map(0, &readRange, &m_mappedData[bufferIndex]);
				core::FatalIfFailed(mapResult, L"定数バッファのマップに失敗しました。");
			}
		}

		/** @brief CPUで作ったデータで書き換える */
		void Copy(UINT frameIndex, const T& data, UINT elementIndex = 0)
		{
			std::uint8_t* destination = static_cast<std::uint8_t*>(m_mappedData[frameIndex]) + static_cast<size_t>(ALIGNED_SIZE) * elementIndex;
			std::memcpy(destination, &data, sizeof(T));
		}

		D3D12_GPU_VIRTUAL_ADDRESS GetGpuVirtualAddress(UINT frameIndex, UINT elementIndex = 0) const
		{
			return m_resources[frameIndex].Get()->GetGPUVirtualAddress() + static_cast<D3D12_GPU_VIRTUAL_ADDRESS>(ALIGNED_SIZE) * elementIndex;
		}


	private:
		GpuResource m_resources[RenderContext::RENDER_TARGET_COUNT]; // バッファ本体

		void* m_mappedData[RenderContext::RENDER_TARGET_COUNT]{}; // Mapで受け取ったCPUの番地
	};
} // namespace fangEngine::render
