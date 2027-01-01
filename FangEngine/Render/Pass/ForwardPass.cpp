/**
 * @file ForwardPass.cpp
 * @brief フォワードの不透明と半透明のメッシュを、sceneTargetに描くパスの実装
 */
#include "ForwardPass.h"

#include <span>

#include "Render/RenderContext.h"

#include "Resource/Model/Model.h"

#include "Render/Scene/FrameData.h"
#include "Render/Scene/FrameTargets.h"


namespace fangEngine::render
{
	namespace
	{
		// シェーダーのファイル名
		constexpr const wchar_t* VERTEX_SHADER_FILE_NAME         = L"ModelVertexShader.cso";
		constexpr const wchar_t* SKINNED_VERTEX_SHADER_FILE_NAME = L"SkinnedModelVertexShader.cso";
		constexpr const wchar_t* PIXEL_SHADER_FILE_NAME          = L"ForwardPixelShader.cso";
	}


	void ForwardPass::Initialize(RenderContext& renderContext)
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
		pipelineStateDesc.NumRenderTargets                                 = 1;                                        // 描き先は1つ
		pipelineStateDesc.RTVFormats[0]                                    = FrameTargets::SCENE_TARGET_FORMAT;        // 描き先と同じ形式
		pipelineStateDesc.DSVFormat                                        = FrameTargets::DEPTH_BUFFER_TARGET_FORMAT; // 深度バッファと同じ形式
		pipelineStateDesc.SampleDesc.Count                                 = 1;                                        // マルチサンプリングしない
		ModelDrawer::CreateOpaquePipelineStates(device, pipelineStateDesc, m_vertexShader, m_skinnedVertexShader, m_opaquePipelineStates);

		// 半透明は後ろの色と混ぜる
		// 深度を書くと、後から描く奥の半透明が隠れるため、比べるだけにする。
		D3D12_RENDER_TARGET_BLEND_DESC& blendDesc = pipelineStateDesc.BlendState.RenderTarget[0];
		blendDesc.BlendEnable    = TRUE;
		blendDesc.SrcBlend       = D3D12_BLEND_SRC_ALPHA;
		blendDesc.DestBlend      = D3D12_BLEND_INV_SRC_ALPHA;
		blendDesc.BlendOp        = D3D12_BLEND_OP_ADD;
		blendDesc.SrcBlendAlpha  = D3D12_BLEND_ONE;
		blendDesc.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
		blendDesc.BlendOpAlpha   = D3D12_BLEND_OP_ADD;
		blendDesc.LogicOp        = D3D12_LOGIC_OP_NOOP;
		pipelineStateDesc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
		pipelineStateDesc.VS          = m_skinnedVertexShader.GetByteCode();
		pipelineStateDesc.InputLayout = ModelDrawer::GetSkinnedInputLayout();
		m_skinnedTransparentPipelineState.Initialize(device, pipelineStateDesc);
		pipelineStateDesc.VS          = m_vertexShader.GetByteCode();
		pipelineStateDesc.InputLayout = ModelDrawer::GetInputLayout();
		m_transparentPipelineState.Initialize(device, pipelineStateDesc);
	}


	void ForwardPass::Render(RenderContext& renderContext, FrameTargets& frameTargets, const FrameData& frameData)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT frameIndex = renderContext.GetBackBufferIndex();
		const ModelDrawer& modelDrawer = *frameData.modelDrawer;

		// sceneTargetと深度バッファを描き先にする
		frameTargets.sceneTarget.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		frameTargets.depthBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE);
		const D3D12_CPU_DESCRIPTOR_HANDLE sceneRTVHandle = frameTargets.sceneTarget.GetRTVHandle();
		const D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = frameTargets.depthBufferTarget.GetDSVHandle();
		commandList->OMSetRenderTargets(1, &sceneRTVHandle, FALSE, &dsvHandle);
		renderContext.SetBackBufferViewport();

		// ルートシグネチャとヒープをセットする
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());
		ID3D12DescriptorHeap* descriptorHeaps[] = { renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);

		// ライトをセットする
		commandList->SetGraphicsRootConstantBufferView(ModelDrawer::enRootParameter_LightConstants, frameData.lightConstantBufferAddress);

		// 不透明、半透明の順に描く
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		modelDrawer.RenderOpaqueMeshes(commandList, frameIndex, *frameData.renderScene, RenderPath::ForwardOpaque, m_opaquePipelineStates);
		RenderForwardTransparent(commandList, frameIndex, *frameData.renderScene, *frameData.renderView, modelDrawer);
	}


	void ForwardPass::RenderForwardTransparent(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene, const RenderView& renderView, const ModelDrawer& modelDrawer)
	{
		// 半透明のメッシュを集め、カメラから物の中心までの距離を持たせる
		const core::Vector3& cameraPosition       = renderView.GetCamera().position;
		const auto&          renderObjects        = renderScene.GetRenderObjects();
		std::uint32_t        transparentDrawCount = 0;
		for (RenderObjectId renderObjectId = 0; renderObjectId < RenderScene::MAX_RENDER_OBJECT_COUNT; ++renderObjectId)
		{
			if (renderObjects.IsAllocated(renderObjectId) == false) continue;
			const RenderObject& renderObject = renderObjects[renderObjectId];

			const core::Vector3 center{ renderObject.world.elements._41, renderObject.world.elements._42, renderObject.world.elements._43 };
			const auto&         meshes = renderObject.model->GetMeshes();
			for (std::uint32_t meshIndex = 0; meshIndex < meshes.size(); ++meshIndex)
			{
				const RenderPath renderPath = SelectRenderPath(renderObject.isVisible, meshes[meshIndex].alphaMode, renderObject.isForwardRendering);
				if (renderPath != RenderPath::ForwardTransparent) continue;
				m_transparentDraws[transparentDrawCount] = MeshDraw{ renderObjectId, meshIndex, core::LengthSquared(center - cameraPosition) };
				++transparentDrawCount;
			}
		}

		// 奥から順に描く
		const std::span<MeshDraw> transparentDraws{ m_transparentDraws.data(), transparentDrawCount };
		SortBackToFront(transparentDraws);
		for (const MeshDraw& meshDraw : transparentDraws)
		{
			const RenderObject& renderObject = renderObjects[meshDraw.renderObjectId];
			modelDrawer.BindObject(commandList, frameIndex, meshDraw.renderObjectId, renderObject);

			const bool            skinned = renderObject.boneMatricesId != RenderScene::INVALID_BONE_MATRICES_ID;
			const resource::Mesh& mesh    = renderObject.model->GetMeshes()[meshDraw.meshIndex];
			modelDrawer.DrawMesh(commandList, renderObject, mesh, skinned ? m_skinnedTransparentPipelineState.GetPipelineState() : m_transparentPipelineState.GetPipelineState());
		}
	}
} // namespace fangEngine::render
