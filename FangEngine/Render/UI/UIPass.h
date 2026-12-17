/**
 * @file UIPass.h
 * @brief UIのQuadをバックバッファへ描くパス
 */
#pragma once
#include <cstdint>
#include <d3d12.h>
#include "Core/Memory/MemoryCounter.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"
#include "Render/GpuResource.h"
#include "Render/RenderContext.h"
#include "Render/Pipeline/PipelineState.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/Shader.h"
#include "UIBatch.h"
#include "UIDrawList.h"


namespace fangEngine::render
{
	/**
	 * @brief UIDrawListのQuadを、並べた順にバックバッファへ描くパス
	 * 持ち主: Application
	 * 持つもの: シェーダー、PSO、フレームごとの頂点バッファ
	 */
	class UIPass : private core::Noncopyable
	{
	public:
		static constexpr std::uint32_t MAX_QUAD_COUNT = 2048; // 超えたらFatal


	public:
		explicit UIPass(core::Memory& memory);
		void Initialize(RenderContext& renderContext);

		void Render(
			ID3D12GraphicsCommandList* commandList,
			ID3D12DescriptorHeap* shaderResourceViewDescriptorHeap,
			UINT frameIndex,
			const UIDrawList& drawList,
			float backBufferWidth,
			float backBufferHeight
		);


	private:
		const PipelineState& GetPipelineState(EnUIQuadType type) const;


	private:
		// 管理対象
		Shader			m_vertexShader;
		Shader			m_solidPixelShader;
		Shader			m_imagePixelShader;
		RootSignature	m_rootSignature;
		PipelineState	m_solidPipelineState;
		PipelineState	m_imagePipelineState;

		// GPUが前のフレームのQuadを読んでいる間に書き換えないよう、フレームの数だけ持つ
		GpuResource	m_vertexBuffers[RenderContext::RENDER_TARGET_COUNT];
		UIVertex*	m_mappedVertices[RenderContext::RENDER_TARGET_COUNT]{};

		core::Vector<UIBatch>	m_batches;	// 毎フレーム確保し直さないよう使い回す
	};
} // namespace fangEngine::render
