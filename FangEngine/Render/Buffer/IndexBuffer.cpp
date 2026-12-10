/**
 * @file IndexBuffer.cpp
 * @brief インデックスバッファを管理するクラスの実装
 */
#include "IndexBuffer.h"
#include <cstring>
#include "Core/Log.h"
#include "Render/RenderContext.h"


namespace fangEngine::render
{
	bool IndexBuffer::Initialize(RenderContext& renderContext, core::EnMemoryCategory category, const void* indices, UINT size, DXGI_FORMAT format)
	{
		// インデックスバッファを作る
		D3D12_RESOURCE_DESC resourceDesc{};
		resourceDesc.Dimension        = D3D12_RESOURCE_DIMENSION_BUFFER;
		resourceDesc.Width            = size;
		resourceDesc.Height           = 1;
		resourceDesc.DepthOrArraySize = 1;
		resourceDesc.MipLevels        = 1;
		resourceDesc.Format           = DXGI_FORMAT_UNKNOWN;
		resourceDesc.SampleDesc.Count = 1;
		resourceDesc.Layout           = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		HRESULT createResourceResult = renderContext.CreateResource(category, D3D12_HEAP_TYPE_UPLOAD, resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, m_resource);
		if (core::LogIfFailed(createResourceResult, L"インデックスバッファの作成に失敗しました。")) return false;

		// インデックスバッファにインデックスのデータを写す
		void* mappedIndices = nullptr;
		D3D12_RANGE readRange{};
		HRESULT mapResult = m_resource.Get()->Map(0, &readRange, &mappedIndices);
		if (core::LogIfFailed(mapResult, L"インデックスバッファのマップに失敗しました。")) return false;
		std::memcpy(mappedIndices, indices, size);
		m_resource.Get()->Unmap(0, nullptr);

		// インデックスバッファのビューに読み方を書く
		m_view.BufferLocation = m_resource.Get()->GetGPUVirtualAddress(); // GPUから見たバッファの場所
		m_view.SizeInBytes    = size;
		m_view.Format         = format;

		return true;
	}
} // namespace fangEngine::render
