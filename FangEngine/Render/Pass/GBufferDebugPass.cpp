/**
 * @file GBufferDebugPass.cpp
 * @brief Gバッファの成分を1つ選び、ImGuiで見せる絵に描くパスの実装
 */
#include "GBufferDebugPass.h"

#include <cstdint>

#include "Render/RenderContext.h"

#include "Render/Scene/GBuffer.h"
#include "Render/Scene/RenderView.h"


namespace fangEngine::render
{
#ifdef FANG_DEBUG_OR_PROFILE

	namespace
	{
		// シェーダーのファイル名
		constexpr const wchar_t*	VERTEX_SHADER_FILE_NAME	= L"DeferredLightingVertexShader.cso";
		constexpr const wchar_t*	PIXEL_SHADER_FILE_NAME	= L"GBufferDebugPixelShader.cso";

		// ImGuiが読む絵の形式
		constexpr DXGI_FORMAT DISPLAY_FORMAT = DXGI_FORMAT_R8G8B8A8_UNORM;

		// ルートパラメータの番号
		enum EnRootParameter : UINT
		{
			enRootParameter_DebugConstants,	// b0：成分と、深度を距離に直す値
			enRootParameter_GBuffer0,		// t0：Gバッファの1枚目
			enRootParameter_GBuffer1,		// t1：Gバッファの2枚目
			enRootParameter_GBuffer2,		// t2：Gバッファの3枚目
			enRootParameter_Depth,			// t3：深度
			enRootParameter_Num
		};

		constexpr UINT TEXTURE_COUNT = enRootParameter_Num - enRootParameter_GBuffer0;

		// b0の値。小さいため、ルート定数で渡す
		struct DebugConstants
		{
			std::uint32_t	channel;
			float			nearClip;
			float			farClip;
		};
	}


	void GBufferDebugPass::Initialize(RenderContext& renderContext)
	{
		ID3D12Device* device = renderContext.GetDevice();

		// シェーダーを読む
		m_vertexShader.Load(VERTEX_SHADER_FILE_NAME);
		m_pixelShader.Load(PIXEL_SHADER_FILE_NAME);

		// ルートシグネチャを作る
		D3D12_DESCRIPTOR_RANGE textureDescriptorRanges[TEXTURE_COUNT]{};
		for (UINT index = 0; index < TEXTURE_COUNT; ++index)
		{
			textureDescriptorRanges[index].RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
			textureDescriptorRanges[index].NumDescriptors                    = 1;
			textureDescriptorRanges[index].BaseShaderRegister                = index;
			textureDescriptorRanges[index].RegisterSpace                     = 0;
			textureDescriptorRanges[index].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
		}

		D3D12_ROOT_PARAMETER rootParameters[enRootParameter_Num]{};
		rootParameters[enRootParameter_DebugConstants].ParameterType            = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		rootParameters[enRootParameter_DebugConstants].Constants.ShaderRegister = 0;
		rootParameters[enRootParameter_DebugConstants].Constants.Num32BitValues = sizeof(DebugConstants) / sizeof(std::uint32_t);
		rootParameters[enRootParameter_DebugConstants].ShaderVisibility         = D3D12_SHADER_VISIBILITY_PIXEL;
		for (UINT index = 0; index < TEXTURE_COUNT; ++index)
		{
			D3D12_ROOT_PARAMETER& rootParameter = rootParameters[enRootParameter_GBuffer0 + index];
			rootParameter.ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			rootParameter.DescriptorTable.NumDescriptorRanges = 1;
			rootParameter.DescriptorTable.pDescriptorRanges   = &textureDescriptorRanges[index];
			rootParameter.ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;
		}

		D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
		rootSignatureDesc.NumParameters = _countof(rootParameters);
		rootSignatureDesc.pParameters   = rootParameters;
		m_rootSignature.Initialize(device, rootSignatureDesc);

		// パイプラインステートを作る
		D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc{};
		pipelineStateDesc.pRootSignature                                   = m_rootSignature.GetRootSignature();
		pipelineStateDesc.VS                                               = m_vertexShader.GetByteCode();
		pipelineStateDesc.PS                                               = m_pixelShader.GetByteCode();
		pipelineStateDesc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
		pipelineStateDesc.SampleMask                                       = UINT_MAX;
		pipelineStateDesc.RasterizerState.FillMode                         = D3D12_FILL_MODE_SOLID;
		pipelineStateDesc.RasterizerState.CullMode                         = D3D12_CULL_MODE_NONE;
		pipelineStateDesc.RasterizerState.DepthClipEnable                  = TRUE;
		pipelineStateDesc.DepthStencilState.DepthEnable                    = FALSE;
		pipelineStateDesc.PrimitiveTopologyType                            = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		pipelineStateDesc.NumRenderTargets                                 = 1;
		pipelineStateDesc.RTVFormats[0]                                    = DISPLAY_FORMAT;
		pipelineStateDesc.DSVFormat                                        = DXGI_FORMAT_UNKNOWN;
		pipelineStateDesc.SampleDesc.Count                                 = 1;
		m_pipelineState.Initialize(device, pipelineStateDesc);

		m_displayRTV = renderContext.GetDescriptorHeaps().GetRTV(enRTVSlot_GBufferDebug);
	}


	void GBufferDebugPass::SetDisplayDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE srvCpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE srvGpuHandle)
	{
		m_displayTarget.Initialize(core::enMemoryCategory_Debug, m_displayRTV, srvCpuHandle, srvGpuHandle);
	}


	void GBufferDebugPass::SetSize(RenderContext& renderContext, UINT width, UINT height)
	{
		if (width == m_width && height == m_height) return;

		// 前のフレームのコマンドやImGuiが今の絵を読んでいるかもしれないため、手放す前に待つ
		renderContext.WaitForGpu();
		m_displayTarget.Create(renderContext, DISPLAY_FORMAT, width, height);
		m_width  = width;
		m_height = height;

		// 作り直した絵はまだ何も描いていない
		m_displayedChannel = enGBufferDebugChannel_None;
	}


	void GBufferDebugPass::Render(
		ID3D12GraphicsCommandList* commandList,
		ID3D12DescriptorHeap* shaderResourceViewDescriptorHeap,
		const GBuffer& gBuffer,
		D3D12_GPU_DESCRIPTOR_HANDLE depthSRV,
		const RenderView& renderView
	)
	{
		// 区間とフレームの時間に混ぜないよう、選んでいない間は描かない
		if (m_channel == enGBufferDebugChannel_None) {
			m_displayedChannel = enGBufferDebugChannel_None;
			return;
		}

		m_displayTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
		const D3D12_CPU_DESCRIPTOR_HANDLE rtv = m_displayTarget.GetRTV();
		commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);

		// ルートシグネチャとパイプラインステートをセットする
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());
		commandList->SetPipelineState(m_pipelineState.GetPipelineState());

		// ヒープをセットする
		ID3D12DescriptorHeap* descriptorHeaps[] = { shaderResourceViewDescriptorHeap };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);

		// 定数とテクスチャをセットする
		const DebugConstants debugConstants{ static_cast<std::uint32_t>(m_channel), renderView.GetCamera().nearClip, renderView.GetCamera().farClip };
		commandList->SetGraphicsRoot32BitConstants(enRootParameter_DebugConstants, sizeof(DebugConstants) / sizeof(std::uint32_t), &debugConstants, 0);
		for (UINT index = 0; index < enGBufferTarget_Num; ++index)
		{
			commandList->SetGraphicsRootDescriptorTable(enRootParameter_GBuffer0 + index, gBuffer.GetSRV(static_cast<EnGBufferTarget>(index)));
		}
		commandList->SetGraphicsRootDescriptorTable(enRootParameter_Depth, depthSRV);

		// 描く
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		commandList->DrawInstanced(3, 1, 0, 0);

		// ImGuiが読むため、読む状態に戻す
		m_displayTarget.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		m_displayedChannel = m_channel;
	}

#else

	void GBufferDebugPass::Initialize(RenderContext&) {}
	void GBufferDebugPass::SetDisplayDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE) {}
	void GBufferDebugPass::SetSize(RenderContext&, UINT, UINT) {}
	void GBufferDebugPass::Render(ID3D12GraphicsCommandList*, ID3D12DescriptorHeap*, const GBuffer&, D3D12_GPU_DESCRIPTOR_HANDLE, const RenderView&) {}

#endif // FANG_DEBUG_OR_PROFILE
} // namespace fangEngine::render
