/**
 * @file DebugLinePass.cpp
 * @brief 当たりの形などを確かめるための線を描くクラスの実装
 */
#include "DebugLinePass.h"

#include <cstring>

#include "Core/Log.h"

#include "Render/Scene/FrameData.h"
#include "Render/Scene/FrameTargets.h"
#include "Render/Scene/RenderView.h"


namespace fangEngine::render
{
#ifdef FANG_DEBUG_OR_PROFILE

	namespace
	{
		// シェーダーのファイル名
		constexpr const wchar_t*	VERTEX_SHADER_FILE_NAME	= L"DebugLineVertexShader.cso";
		constexpr const wchar_t*	PIXEL_SHADER_FILE_NAME	= L"DebugLinePixelShader.cso";

		constexpr UINT MAX_VERTEX_COUNT = DebugLinePass::MAX_LINE_COUNT * 2;

		const D3D12_INPUT_ELEMENT_DESC INPUT_ELEMENT_DESCS[] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "COLOR",    0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		};

		// ルートパラメータの番号
		enum EnRootParameter : UINT
		{
			enRootParameter_ViewProjection,	// b0：ビュー行列とプロジェクション行列の積
			enRootParameter_Num
		};

		// ビュー行列とプロジェクション行列の積を、b0の32ビットの定数16個で渡す
		constexpr UINT VIEW_PROJECTION_VALUE_COUNT = 16;
	}


	void DebugLinePass::Initialize(RenderContext& renderContext)
	{
		ID3D12Device* device = renderContext.GetDevice();

		// シェーダーを読む
		m_vertexShader.Load(VERTEX_SHADER_FILE_NAME);
		m_pixelShader.Load(PIXEL_SHADER_FILE_NAME);

		// ルートシグネチャを作る
		D3D12_ROOT_PARAMETER rootParameters[enRootParameter_Num]{};
		rootParameters[enRootParameter_ViewProjection].ParameterType            = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		rootParameters[enRootParameter_ViewProjection].Constants.ShaderRegister = 0;
		rootParameters[enRootParameter_ViewProjection].Constants.Num32BitValues = VIEW_PROJECTION_VALUE_COUNT;
		rootParameters[enRootParameter_ViewProjection].ShaderVisibility         = D3D12_SHADER_VISIBILITY_VERTEX;

		D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
		rootSignatureDesc.Flags         = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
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
		pipelineStateDesc.DepthStencilState.DepthEnable                    = FALSE; // モデルの中にあるカプセルも見せるため
		pipelineStateDesc.InputLayout                                      = { INPUT_ELEMENT_DESCS, _countof(INPUT_ELEMENT_DESCS) };
		pipelineStateDesc.PrimitiveTopologyType                            = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
		pipelineStateDesc.NumRenderTargets                                 = 1;
		pipelineStateDesc.RTVFormats[0]                                    = FrameTargets::SCENE_TARGET_FORMAT;
		pipelineStateDesc.DSVFormat                                        = DXGI_FORMAT_UNKNOWN; // 深度を比べないため、DSVは付けない
		pipelineStateDesc.SampleDesc.Count                                 = 1;
		m_pipelineState.Initialize(device, pipelineStateDesc);

		// フレームごとの頂点バッファを作る
		D3D12_RESOURCE_DESC resourceDesc{};
		resourceDesc.Dimension        = D3D12_RESOURCE_DIMENSION_BUFFER;
		resourceDesc.Width            = sizeof(LineVertex) * MAX_VERTEX_COUNT;
		resourceDesc.Height           = 1;
		resourceDesc.DepthOrArraySize = 1;
		resourceDesc.MipLevels        = 1;
		resourceDesc.Format           = DXGI_FORMAT_UNKNOWN;
		resourceDesc.SampleDesc.Count = 1;
		resourceDesc.Layout           = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		for (UINT frameIndex = 0; frameIndex < RenderContext::RENDER_TARGET_COUNT; ++frameIndex)
		{
			HRESULT result = renderContext.CreateResource(core::enMemoryCategory_Debug, D3D12_HEAP_TYPE_UPLOAD, resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, m_vertexBuffers[frameIndex]);
			core::FatalIfFailed(result, L"デバッグの線の頂点バッファの作成に失敗しました。");

			// Mapしたまま持ち、毎フレーム書く
			D3D12_RANGE readRange{};
			m_vertexBuffers[frameIndex].Get()->Map(0, &readRange, reinterpret_cast<void**>(&m_mappedVertices[frameIndex]));
		}

		m_pendingVertices.reserve(MAX_VERTEX_COUNT);
	}


	void DebugLinePass::AddLine(const core::Vector3& start, const core::Vector3& end, const core::Vector3& color)
	{
		// 毎フレーム確保し直さないよう、最初に取った分を超えたら捨てる
		if (m_pendingVertices.size() >= MAX_VERTEX_COUNT) return;

		m_pendingVertices.push_back(LineVertex{ start, color });
		m_pendingVertices.push_back(LineVertex{ end, color });
	}


	void DebugLinePass::Render(RenderContext& renderContext, FrameTargets& frameTargets, const FrameData& frameData)
	{
		if (m_pendingVertices.empty()) return;

		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT frameIndex = renderContext.GetBackBufferIndex();

		// sceneTargetを描き先にする
		frameTargets.sceneTarget.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		const D3D12_CPU_DESCRIPTOR_HANDLE sceneRTVHandle = frameTargets.sceneTarget.GetRTVHandle();
		commandList->OMSetRenderTargets(1, &sceneRTVHandle, FALSE, nullptr);
		renderContext.SetBackBufferViewport();

		// 積んだ線を、このフレームの頂点バッファへ写す
		const UINT vertexCount = static_cast<UINT>(m_pendingVertices.size());
		std::memcpy(m_mappedVertices[frameIndex], m_pendingVertices.data(), sizeof(LineVertex) * vertexCount);
		m_pendingVertices.clear();

		D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
		vertexBufferView.BufferLocation = m_vertexBuffers[frameIndex].Get()->GetGPUVirtualAddress();
		vertexBufferView.SizeInBytes    = sizeof(LineVertex) * vertexCount;
		vertexBufferView.StrideInBytes  = sizeof(LineVertex);

		// ルートシグネチャとパイプラインステートをセットする
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());
		commandList->SetPipelineState(m_pipelineState.GetPipelineState());

		// 定数をセットする
		commandList->SetGraphicsRoot32BitConstants(enRootParameter_ViewProjection, VIEW_PROJECTION_VALUE_COUNT, &frameData.renderView->GetViewProjection().elements, 0);

		// 描く
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_LINELIST);
		commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
		commandList->DrawInstanced(vertexCount, 1, 0, 0);
	}

#else

	void DebugLinePass::Initialize(RenderContext&) {}
	void DebugLinePass::AddLine(const core::Vector3&, const core::Vector3&, const core::Vector3&) {}
	void DebugLinePass::Render(RenderContext&, FrameTargets&, const FrameData&) {}

#endif // FANG_DEBUG_OR_PROFILE
} // namespace fangEngine::render
