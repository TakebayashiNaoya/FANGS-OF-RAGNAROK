/**
 * @file GBufferPass.cpp
 * @brief ディファードのメッシュの素材を、Gバッファに描くパスの実装
 */
#include "GBufferPass.h"

#include "Render/RenderContext.h"

#include "Render/Scene/FrameData.h"
#include "Render/Scene/FrameTargets.h"


namespace fangEngine::render
{
	namespace
	{
		// シェーダーのファイル名
		constexpr const wchar_t* VERTEX_SHADER_FILE_NAME         = L"ModelVertexShader.cso";
		constexpr const wchar_t* SKINNED_VERTEX_SHADER_FILE_NAME = L"SkinnedModelVertexShader.cso";
		constexpr const wchar_t* PIXEL_SHADER_FILE_NAME          = L"RenderToGBufferPixelShader.cso";
	}


	void GBufferPass::Initialize(RenderContext& renderContext)
	{
		ID3D12Device* device = renderContext.GetDevice();

		// シェーダーを読む
		m_vertexShader.Load(VERTEX_SHADER_FILE_NAME);
		m_skinnedVertexShader.Load(SKINNED_VERTEX_SHADER_FILE_NAME);
		m_pixelShader.Load(PIXEL_SHADER_FILE_NAME);

		// ルートシグネチャを作る
		ModelDrawer::CreateRootSignature(device, m_rootSignature);

		// パイプラインステートを作る
		// 頂点シェーダーと頂点の読み方は、ModelDrawerが組ごとに入れる。
		D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc{};
		pipelineStateDesc.pRootSignature                                   = m_rootSignature.GetRootSignature();
		pipelineStateDesc.PS                                               = m_pixelShader.GetByteCode();
		pipelineStateDesc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;             // RGBA全部書き込む
		pipelineStateDesc.SampleMask                                       = UINT_MAX;                                 // 全てのピクセルを描く
		pipelineStateDesc.RasterizerState.FillMode                         = D3D12_FILL_MODE_SOLID;                    // 中を塗る
		pipelineStateDesc.RasterizerState.CullMode                         = D3D12_CULL_MODE_BACK;                     // 裏面は描かない
		pipelineStateDesc.RasterizerState.DepthClipEnable                  = TRUE;                                     // クリッピングする
		pipelineStateDesc.DepthStencilState.DepthEnable                    = TRUE;                                     // 深度で前後を比べる
		pipelineStateDesc.DepthStencilState.DepthWriteMask                 = D3D12_DEPTH_WRITE_MASK_ALL;               // 深度バッファに書き込む
		pipelineStateDesc.DepthStencilState.DepthFunc                      = D3D12_COMPARISON_FUNC_LESS;               // 今より手前なら描く
		pipelineStateDesc.PrimitiveTopologyType                            = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;   // 三角形を描く
		pipelineStateDesc.NumRenderTargets                                 = enGBufferSurface_Num;                     // Gバッファの3枚に描く
		for (UINT index = 0; index < enGBufferSurface_Num; ++index)
		{
			pipelineStateDesc.RTVFormats[index] = GBufferTarget::GetFormat(static_cast<EnGBufferSurface>(index));
		}
		pipelineStateDesc.DSVFormat                                        = FrameTargets::DEPTH_BUFFER_TARGET_FORMAT; // 深度バッファと同じ形式
		pipelineStateDesc.SampleDesc.Count                                 = 1;                                        // マルチサンプリングしない
		ModelDrawer::CreateOpaquePipelineStates(device, pipelineStateDesc, m_vertexShader, m_skinnedVertexShader, m_pipelineStates);
	}


	void GBufferPass::Render(RenderContext& renderContext, FrameTargets& frameTargets, const FrameData& frameData)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT frameIndex = renderContext.GetBackBufferIndex();

		// Gバッファと深度バッファを描き先にし、深度を消す
		frameTargets.gBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		frameTargets.depthBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE);
		const D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = frameTargets.depthBufferTarget.GetDSVHandle();
		commandList->OMSetRenderTargets(enGBufferSurface_Num, frameTargets.gBufferTarget.GetRTVHandles().data(), FALSE, &dsvHandle);
		renderContext.SetBackBufferViewport();
		commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

		// ルートシグネチャとヒープをセットする
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());
		ID3D12DescriptorHeap* descriptorHeaps[] = { renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);

		// ライトをセットする
		commandList->SetGraphicsRootConstantBufferView(ModelDrawer::enRootParameter_LightConstants, frameData.lightConstantBufferAddress);

		// 描く
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		frameData.modelDrawer->RenderOpaqueMeshes(commandList, frameIndex, *frameData.renderScene, RenderPath::Deferred, m_pipelineStates);
	}
} // namespace fangEngine::render
