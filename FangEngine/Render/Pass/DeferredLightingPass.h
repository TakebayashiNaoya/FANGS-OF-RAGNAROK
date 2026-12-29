/**
 * @file DeferredLightingPass.h
 * @brief Gバッファと深度を読み、画面全体にライトを当てるパス
 */
#pragma once
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"

#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"


namespace fangEngine::render
{
	// 前方宣言
	class GBuffer;
	class RenderContext;
	class RenderView;


	/**
	 * @brief Gバッファと深度を読み、画面全体にライトを当てるパス
	 */
	class DeferredLightingPass : private core::Noncopyable
	{
	public:
		explicit DeferredLightingPass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Render)
			, m_pixelShader(memory, core::enMemoryCategory_Render)
		{}

		void Initialize(RenderContext& renderContext);

		/** @brief 画面を覆う三角形を1つ描く。描き先とリソースの状態は呼ぶ側がそろえる */
		void Render(
			ID3D12GraphicsCommandList* commandList,
			ID3D12DescriptorHeap* shaderResourceViewDescriptorHeap,
			const GBuffer& gBuffer,
			D3D12_GPU_DESCRIPTOR_HANDLE depthSRV,
			const RenderView& renderView,
			D3D12_GPU_VIRTUAL_ADDRESS lightConstantBufferAddress
		);


	private:
		Shader        m_vertexShader;
		Shader        m_pixelShader;
		RootSignature m_rootSignature;
		PipelineState m_pipelineState;
	};
} // namespace fangEngine::render
