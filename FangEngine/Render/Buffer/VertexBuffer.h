/**
 * @file VertexBuffer.h
 * @brief 頂点バッファを管理するクラス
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
	 * @brief 頂点バッファを管理するクラス
	 */
	class VertexBuffer : private core::Noncopyable
	{
	public:
		void Initialize(RenderContext& renderContext, core::EnMemoryCategory category, const void* vertices, UINT size, UINT stride);

		inline const D3D12_VERTEX_BUFFER_VIEW& GetView() const { return m_view; }


	private:
		GpuResource              m_resource; // 頂点のデータを入れるバッファ
		D3D12_VERTEX_BUFFER_VIEW m_view{};   // GPUにバッファの読み方を伝える札
	};
} // namespace fangEngine::render
