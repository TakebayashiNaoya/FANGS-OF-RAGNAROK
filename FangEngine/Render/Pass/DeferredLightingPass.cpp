/**
 * @file DeferredLightingPass.cpp
 * @brief Gバッファと深度を読み、画面全体にライトを当てるパスの実装
 */
#include "DeferredLightingPass.h"

#include "Render/RenderContext.h"

#include "Render/Scene/FrameData.h"
#include "Render/Scene/FrameTargets.h"
#include "Render/Scene/RenderView.h"


namespace fangEngine::render
{
	namespace
	{
		// シェーダーのファイル名
		constexpr const wchar_t*	VERTEX_SHADER_FILE_NAME	= L"FullScreenVertexShader.cso";
		constexpr const wchar_t*	PIXEL_SHADER_FILE_NAME	= L"DeferredLightingPixelShader.cso";

		// ルートパラメータの番号
		enum EnRootParameter : UINT
		{
			enRootParameter_InverseViewProjection,	// b0：逆ビュー射影行列
			enRootParameter_LightConstants,			// b2：シーンの光
			enRootParameter_GBuffer0,				// t0：Gバッファの1枚目
			enRootParameter_GBuffer1,				// t1：Gバッファの2枚目
			enRootParameter_GBuffer2,				// t2：Gバッファの3枚目
			enRootParameter_Depth,					// t3：深度
			enRootParameter_Num
		};

		constexpr UINT TEXTURE_COUNT = enRootParameter_Num - enRootParameter_GBuffer0;

		// 逆ビュー射影行列を、b0の32ビットの定数16個で渡す
		constexpr UINT INVERSE_VIEW_PROJECTION_VALUE_COUNT = 16;
	}


	void DeferredLightingPass::Initialize(RenderContext& renderContext)
	{
		ID3D12Device* device = renderContext.GetDevice();

		// シェーダーを読む
		m_vertexShader.Load(VERTEX_SHADER_FILE_NAME);
		m_pixelShader.Load(PIXEL_SHADER_FILE_NAME);

		// ルートシグネチャを作る
		// t0〜t3を1つずつ読む設定を作る
		D3D12_DESCRIPTOR_RANGE textureDescriptorRanges[TEXTURE_COUNT]{};
		for (UINT index = 0; index < TEXTURE_COUNT; ++index)
		{
			textureDescriptorRanges[index].RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
			textureDescriptorRanges[index].NumDescriptors                    = 1;
			textureDescriptorRanges[index].BaseShaderRegister                = index;
			textureDescriptorRanges[index].RegisterSpace                     = 0;
			textureDescriptorRanges[index].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
		}

		// ルートパラメータを作る。全部ピクセルシェーダーで使う
		D3D12_ROOT_PARAMETER rootParameters[enRootParameter_Num]{};
		rootParameters[enRootParameter_InverseViewProjection].ParameterType            = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		rootParameters[enRootParameter_InverseViewProjection].Constants.ShaderRegister = 0;
		rootParameters[enRootParameter_InverseViewProjection].Constants.Num32BitValues = INVERSE_VIEW_PROJECTION_VALUE_COUNT;
		rootParameters[enRootParameter_InverseViewProjection].ShaderVisibility         = D3D12_SHADER_VISIBILITY_PIXEL;
		rootParameters[enRootParameter_LightConstants].ParameterType             = D3D12_ROOT_PARAMETER_TYPE_CBV;
		rootParameters[enRootParameter_LightConstants].Descriptor.ShaderRegister = 2;
		rootParameters[enRootParameter_LightConstants].ShaderVisibility          = D3D12_SHADER_VISIBILITY_PIXEL;
		for (UINT index = 0; index < TEXTURE_COUNT; ++index)
		{
			D3D12_ROOT_PARAMETER& rootParameter = rootParameters[enRootParameter_GBuffer0 + index];
			rootParameter.ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			rootParameter.DescriptorTable.NumDescriptorRanges = 1;
			rootParameter.DescriptorTable.pDescriptorRanges   = &textureDescriptorRanges[index];
			rootParameter.ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;
		}

		// 読むのはピクセルの位置ちょうどのため、サンプラーは使わない
		D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
		rootSignatureDesc.NumParameters = _countof(rootParameters);
		rootSignatureDesc.pParameters   = rootParameters;
		m_rootSignature.Initialize(device, rootSignatureDesc);

		// パイプラインステートを作る
		// 頂点バッファを使わず、深度も比べずに画面全体を描く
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
		pipelineStateDesc.RTVFormats[0]                                    = FrameTargets::SCENE_TARGET_FORMAT;
		pipelineStateDesc.DSVFormat                                        = DXGI_FORMAT_UNKNOWN; // 深度はSRVで読むため、DSVは付けない
		pipelineStateDesc.SampleDesc.Count                                 = 1;
		m_pipelineState.Initialize(device, pipelineStateDesc);
	}


	void DeferredLightingPass::Render(RenderContext& renderContext, FrameTargets& frameTargets, const FrameData& frameData)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();

		// sceneTargetを描き先にし、Gバッファと深度バッファを読む状態にする
		frameTargets.sceneTarget.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		frameTargets.gBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		frameTargets.depthBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		const D3D12_CPU_DESCRIPTOR_HANDLE sceneRTVHandle = frameTargets.sceneTarget.GetRTVHandle();
		commandList->OMSetRenderTargets(1, &sceneRTVHandle, FALSE, nullptr);
		renderContext.SetBackBufferViewport();

		// モデルのない所はこのパスが描かないため、先に消す
		commandList->ClearRenderTargetView(sceneRTVHandle, FrameTargets::SCENE_TARGET_CLEAR_COLOR.data(), 0, nullptr);

		// ルートシグネチャとパイプラインステートをセットする
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());
		commandList->SetPipelineState(m_pipelineState.GetPipelineState());

		// ヒープをセットする
		ID3D12DescriptorHeap* descriptorHeaps[] = { renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);

		// 定数とテクスチャをセットする
		commandList->SetGraphicsRoot32BitConstants(enRootParameter_InverseViewProjection, INVERSE_VIEW_PROJECTION_VALUE_COUNT, &frameData.renderView->GetInverseViewProjection().elements, 0);
		commandList->SetGraphicsRootConstantBufferView(enRootParameter_LightConstants, frameData.lightConstantBufferAddress);
		for (UINT index = 0; index < enGBufferSurface_Num; ++index)
		{
			commandList->SetGraphicsRootDescriptorTable(enRootParameter_GBuffer0 + index, frameTargets.gBufferTarget.GetSRVHandle(static_cast<EnGBufferSurface>(index)));
		}
		commandList->SetGraphicsRootDescriptorTable(enRootParameter_Depth, frameTargets.depthBufferTarget.GetSRVHandle());

		// 描く
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		commandList->DrawInstanced(3, 1, 0, 0);
	}
} // namespace fangEngine::render
