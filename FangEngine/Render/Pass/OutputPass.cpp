/**
 * @file OutputPass.cpp
 * @brief シーンの絵を、画面に出す描き先へ写すパスの実装
 */
#include "OutputPass.h"

#include "Render/RenderContext.h"

#include "Render/Scene/FrameTargets.h"


namespace fangEngine::render
{
	namespace
	{
		// シェーダーのファイル名
		constexpr const wchar_t*	VERTEX_SHADER_FILE_NAME	= L"FullScreenVertexShader.cso";
		constexpr const wchar_t*	PIXEL_SHADER_FILE_NAME	= L"OutputPixelShader.cso";

		// ルートパラメータの番号
		enum EnRootParameter : UINT
		{
			enRootParameter_Scene,	// t0：シーンの絵
			enRootParameter_Num
		};
	}


	void OutputPass::Initialize(RenderContext& renderContext)
	{
		ID3D12Device* device = renderContext.GetDevice();

		// シェーダーを読む
		m_vertexShader.Load(VERTEX_SHADER_FILE_NAME);
		m_pixelShader.Load(PIXEL_SHADER_FILE_NAME);

		// ルートシグネチャを作る
		D3D12_DESCRIPTOR_RANGE sceneDescriptorRange{};
		sceneDescriptorRange.RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		sceneDescriptorRange.NumDescriptors                    = 1;
		sceneDescriptorRange.BaseShaderRegister                = 0;
		sceneDescriptorRange.RegisterSpace                     = 0;
		sceneDescriptorRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

		D3D12_ROOT_PARAMETER rootParameters[enRootParameter_Num]{};
		rootParameters[enRootParameter_Scene].ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		rootParameters[enRootParameter_Scene].DescriptorTable.NumDescriptorRanges = 1;
		rootParameters[enRootParameter_Scene].DescriptorTable.pDescriptorRanges   = &sceneDescriptorRange;
		rootParameters[enRootParameter_Scene].ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;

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
		pipelineStateDesc.RTVFormats[0]                                    = RenderContext::RENDER_TARGET_FORMAT;
		pipelineStateDesc.DSVFormat                                        = DXGI_FORMAT_UNKNOWN; // 深度を比べないため、DSVは付けない
		pipelineStateDesc.SampleDesc.Count                                 = 1;
		m_pipelineState.Initialize(device, pipelineStateDesc);
	}


	void OutputPass::Render(RenderContext& renderContext, FrameTargets& frameTargets, const FrameData&)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();

		// outputTargetを描き先にし、sceneTargetを読む状態にする
		// 画面の全部を上書きするため、先に消さない。
		frameTargets.outputTarget->Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		frameTargets.sceneTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		const D3D12_CPU_DESCRIPTOR_HANDLE outputRTVHandle = frameTargets.outputTarget->GetRTVHandle();
		commandList->OMSetRenderTargets(1, &outputRTVHandle, FALSE, nullptr);
		renderContext.SetBackBufferViewport();

		// ルートシグネチャとパイプラインステートをセットする
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());
		commandList->SetPipelineState(m_pipelineState.GetPipelineState());

		// ヒープとテクスチャをセットする
		ID3D12DescriptorHeap* descriptorHeaps[] = { renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);
		commandList->SetGraphicsRootDescriptorTable(enRootParameter_Scene, frameTargets.sceneTarget.GetSRVHandle());

		// 描く
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		commandList->DrawInstanced(3, 1, 0, 0);
	}
} // namespace fangEngine::render
