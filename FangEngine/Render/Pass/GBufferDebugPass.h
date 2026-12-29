/**
 * @file GBufferDebugPass.h
 * @brief Gバッファの成分を1つ選び、ImGuiで見せる絵に描くパス
 */
#pragma once
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"

#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"

#include "Render/RenderTarget.h"


namespace fangEngine::render
{
	// 前方宣言
	class GBuffer;
	class RenderContext;
	class RenderView;


	/** @brief 見せる成分。番号はGBufferDebugPixelShader.hlsliと同じにする */
	enum EnGBufferDebugChannel
	{
		enGBufferDebugChannel_None,
		enGBufferDebugChannel_BaseColor,
		enGBufferDebugChannel_Normal,
		enGBufferDebugChannel_Metallic,
		enGBufferDebugChannel_Roughness,
		enGBufferDebugChannel_Depth,
		enGBufferDebugChannel_Num,
	};


	/**
	 * @brief Gバッファの成分を1つ選び、ImGuiで見せる絵に描くパス
	 * Debug/Profileだけで動き、Releaseでは何もしない。
	 */
	class GBufferDebugPass : private core::Noncopyable
	{
	public:
		explicit GBufferDebugPass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Debug)
			, m_pixelShader(memory, core::enMemoryCategory_Debug)
		{}

		void Initialize(RenderContext& renderContext);

		/** @brief 見せる絵のSRVの枠を受け取る。ImGuiが読むため、ImGuiのヒープの枠を渡す */
		void SetDisplayDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE srvCpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE srvGpuHandle);

		/** @brief 大きさが今と違うときだけ、GPUを待って作り直す */
		void SetSize(RenderContext& renderContext, UINT width, UINT height);

		/** @brief 選んだ成分を描く。なしのときは描かない */
		void Render(
			ID3D12GraphicsCommandList* commandList,
			ID3D12DescriptorHeap* shaderResourceViewDescriptorHeap,
			const GBuffer& gBuffer,
			D3D12_GPU_DESCRIPTOR_HANDLE depthSRV,
			const RenderView& renderView
		);

		void SetChannel(EnGBufferDebugChannel channel) { m_channel = channel; }
		EnGBufferDebugChannel GetChannel() const { return m_channel; }

		/** @brief 見せる絵に今描いてある成分。描いていなければなし */
		EnGBufferDebugChannel GetDisplayedChannel() const { return m_displayedChannel; }
		D3D12_GPU_DESCRIPTOR_HANDLE GetDisplaySRV() const { return m_displayTarget.GetSRV(); }


	private:
		Shader        m_vertexShader;
		Shader        m_pixelShader;
		RootSignature m_rootSignature;
		PipelineState m_pipelineState;

		RenderTarget                m_displayTarget;
		D3D12_CPU_DESCRIPTOR_HANDLE m_displayRTV{}; // SRVの枠が届くまで覚えておく
		UINT                        m_width  = 0;
		UINT                        m_height = 0;

		EnGBufferDebugChannel m_channel          = enGBufferDebugChannel_None;
		EnGBufferDebugChannel m_displayedChannel = enGBufferDebugChannel_None; // ImGuiは選んだ後に動くため、選んだ成分と分けて持つ
	};
} // namespace fangEngine::render
