/**
 * @file IndexBuffer.h
 * @brief インデックスバッファを管理するクラス
 */
#pragma once
#include <d3d12.h>

#include "Core/Memory/MemoryCounter.h"
#include "Core/Noncopyable.h"

#include "Render/GpuResource.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/**
	 * @brief インデックスバッファを管理するクラス
	 */
	class IndexBuffer : private core::Noncopyable
	{
	public:
		void Initialize(RenderContext& renderContext, core::EnMemoryCategory category, const void* indices, UINT size, DXGI_FORMAT format);

		inline const D3D12_INDEX_BUFFER_VIEW& GetView() const { return m_view; }


	private:
		GpuResource              m_resource; // インデックスのデータを入れるバッファ
		D3D12_INDEX_BUFFER_VIEW  m_view{};   // GPUにバッファの読み方を伝える札
	};
} // namespace fangEngine::render
