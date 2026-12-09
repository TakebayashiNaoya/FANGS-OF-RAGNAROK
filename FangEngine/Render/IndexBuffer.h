/**
 * @file IndexBuffer.h
 * @brief インデックスバッファを管理するクラス
 */
#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include "Core/Noncopyable.h"


namespace fangEngine::render
{
	/**
	 * @brief インデックスバッファを管理するクラス
	 */
	class IndexBuffer : private core::Noncopyable
	{
	public:
		bool Initialize(ID3D12Device* device, const void* indices, UINT size, DXGI_FORMAT format);

		inline const D3D12_INDEX_BUFFER_VIEW& GetView() const { return m_view; }
		inline size_t GetGpuMemorySize() const { return m_gpuMemorySize; }


	private:
		Microsoft::WRL::ComPtr<ID3D12Resource> m_resource; // インデックスのデータを入れるバッファ
		D3D12_INDEX_BUFFER_VIEW                m_view{};   // GPUにバッファの読み方を伝える札
		size_t                                 m_gpuMemorySize = 0;
	};
} // namespace fangEngine::render
