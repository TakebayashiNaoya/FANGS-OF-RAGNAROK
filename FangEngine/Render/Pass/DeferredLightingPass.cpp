/**
 * @file DeferredLightingPass.cpp
 * @brief Gバッファと深度を読み、画面全体にライトを当てるパスの実装
 */
#include "DeferredLightingPass.h"

#include "Render/DepthTarget.h"
#include "Render/RenderContext.h"

#include "Render/Scene/FrameTargetFormats.h"
#include "Render/Scene/GBufferTarget.h"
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
			enRootParameter_LightConstants,			// b2：シーンのライト
			enRootParameter_ShadowConstants,		// b3：影の行列と設定
			enRootParameter_GBuffer0,				// t0：Gバッファの1枚目
			enRootParameter_GBuffer1,				// t1：Gバッファの2枚目
			enRootParameter_GBuffer2,				// t2：Gバッファの3枚目
			enRootParameter_Depth,					// t3：深度
			enRootParameter_ShadowMap,				// t4：シャドウマップ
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
		// t0〜t4を1つずつ読む設定を作る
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
		rootParameters[enRootParameter_ShadowConstants].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
		rootParameters[enRootParameter_ShadowConstants].Descriptor.ShaderRegister = 3;
		rootParameters[enRootParameter_ShadowConstants].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
		for (UINT index = 0; index < TEXTURE_COUNT; ++index)
		{
			D3D12_ROOT_PARAMETER& rootParameter = rootParameters[enRootParameter_GBuffer0 + index];
			rootParameter.ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			rootParameter.DescriptorTable.NumDescriptorRanges = 1;
			rootParameter.DescriptorTable.pDescriptorRanges   = &textureDescriptorRanges[index];
			rootParameter.ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;
		}

		// シャドウマップの深度と比べるサンプラーを作る
		// Gバッファと深度は、ピクセルの位置ちょうどを読むため、サンプラーを使わない。
		D3D12_STATIC_SAMPLER_DESC staticSamplerDescs[2]{};
		for (UINT index = 0; index < _countof(staticSamplerDescs); ++index) {
			staticSamplerDescs[index].AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			staticSamplerDescs[index].AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			staticSamplerDescs[index].AddressW = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			staticSamplerDescs[index].ComparisonFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
			staticSamplerDescs[index].BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE; // 範囲の外は影にしない
			staticSamplerDescs[index].MaxLOD = D3D12_FLOAT32_MAX;
			staticSamplerDescs[index].ShaderRegister = index;
			staticSamplerDescs[index].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
		}
		staticSamplerDescs[0].Filter = D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT; // s0：PCFで使う
		staticSamplerDescs[1].Filter = D3D12_FILTER_COMPARISON_MIN_MAG_MIP_POINT; // s1：PCFなしで使う

		D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
		rootSignatureDesc.NumParameters = _countof(rootParameters);
		rootSignatureDesc.pParameters   = rootParameters;
		rootSignatureDesc.NumStaticSamplers = _countof(staticSamplerDescs);
		rootSignatureDesc.pStaticSamplers = staticSamplerDescs;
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
		pipelineStateDesc.RTVFormats[0]                                    = SCENE_TARGET_FORMAT;
		pipelineStateDesc.DSVFormat                                        = DXGI_FORMAT_UNKNOWN; // 深度はSRVで読むため、DSVは付けない
		pipelineStateDesc.SampleDesc.Count                                 = 1;
		m_pipelineState.Initialize(device, pipelineStateDesc);
	}


	void DeferredLightingPass::Render(RenderContext& renderContext, const GBufferTarget& gBufferTarget, const DepthTarget& depthBufferTarget, const DepthTarget& shadowMapTarget, const RenderView& renderView, D3D12_GPU_VIRTUAL_ADDRESS lightConstantBufferAddress, D3D12_GPU_VIRTUAL_ADDRESS shadowConstantBufferAddress)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();

		// ルートシグネチャとパイプラインステートをセットする
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());
		commandList->SetPipelineState(m_pipelineState.GetPipelineState());

		// ヒープをセットする
		ID3D12DescriptorHeap* descriptorHeaps[] = { renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);

		// 定数とテクスチャをセットする
		commandList->SetGraphicsRoot32BitConstants(enRootParameter_InverseViewProjection, INVERSE_VIEW_PROJECTION_VALUE_COUNT, &renderView.GetInverseViewProjection().elements, 0);
		commandList->SetGraphicsRootConstantBufferView(enRootParameter_LightConstants, lightConstantBufferAddress);
		commandList->SetGraphicsRootConstantBufferView(enRootParameter_ShadowConstants, shadowConstantBufferAddress);
		for (UINT index = 0; index < enGBufferSurface_Num; ++index)
		{
			commandList->SetGraphicsRootDescriptorTable(enRootParameter_GBuffer0 + index, gBufferTarget.GetSRVHandle(static_cast<EnGBufferSurface>(index)));
		}
		commandList->SetGraphicsRootDescriptorTable(enRootParameter_Depth, depthBufferTarget.GetSRVHandle());
		commandList->SetGraphicsRootDescriptorTable(enRootParameter_ShadowMap, shadowMapTarget.GetSRVHandle());

		// 描く
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		commandList->DrawInstanced(3, 1, 0, 0);
	}
} // namespace fangEngine::render
