/**
 * @file DebugLineRenderer.cpp
 * @brief 当たりの形などを確かめるための線を描くクラスの実装
 */
#include "DebugLineRenderer.h"
#include <cstring>
#include "Core/Log.h"
#include "GpuMemory.h"


namespace fangEngine::render
{
	DebugLineRenderer::~DebugLineRenderer()
	{
		if (m_gpuMemoryCounter == nullptr) return;

		m_gpuMemoryCounter->Subtract(core::enMemoryCategory_Other, m_gpuMemorySize);
	}


#ifdef FANG_DEBUG_OR_PROFILE

	namespace
	{
		constexpr UINT MAX_VERTEX_COUNT = DebugLineRenderer::MAX_LINE_COUNT * 2;

		const D3D12_INPUT_ELEMENT_DESC INPUT_ELEMENT_DESCS[] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "COLOR",    0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		};

		// ビュー行列とプロジェクション行列の積を、b0の32ビットの定数16個で渡す
		constexpr UINT VIEW_PROJECTION_VALUE_COUNT = 16;
	}


	bool DebugLineRenderer::Initialize(ID3D12Device* device, core::MemoryCounter& gpuMemoryCounter)
	{
		D3D12_ROOT_PARAMETER rootParameter{};
		rootParameter.ParameterType            = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		rootParameter.Constants.ShaderRegister = 0;
		rootParameter.Constants.Num32BitValues = VIEW_PROJECTION_VALUE_COUNT;
		rootParameter.ShaderVisibility         = D3D12_SHADER_VISIBILITY_VERTEX;

		D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
		rootSignatureDesc.Flags         = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
		rootSignatureDesc.NumParameters = 1;
		rootSignatureDesc.pParameters   = &rootParameter;

		if (m_vertexShader.Load(L"DebugLineVertexShader.cso") == false) return false;
		if (m_pixelShader.Load(L"DebugLinePixelShader.cso") == false) return false;
		if (m_rootSignature.Initialize(device, rootSignatureDesc) == false) return false;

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
		pipelineStateDesc.RTVFormats[0]                                    = RenderContext::RENDER_TARGET_FORMAT;
		pipelineStateDesc.DSVFormat                                        = RenderContext::DEPTH_STENCIL_FORMAT;
		pipelineStateDesc.SampleDesc.Count                                 = 1;
		if (m_pipelineState.Initialize(device, pipelineStateDesc) == false) return false;

		D3D12_HEAP_PROPERTIES heapProperties{};
		heapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;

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
			HRESULT result = device->CreateCommittedResource(
				&heapProperties,
				D3D12_HEAP_FLAG_NONE,
				&resourceDesc,
				D3D12_RESOURCE_STATE_GENERIC_READ,
				nullptr,
				IID_PPV_ARGS(&m_vertexBuffers[frameIndex])
			);
			if (core::LogIfFailed(result, L"デバッグの線の頂点バッファの作成に失敗しました。")) return false;
			m_gpuMemorySize += QueryGpuMemorySize(m_vertexBuffers[frameIndex].Get());

			// Mapしたまま持ち、毎フレーム書く
			D3D12_RANGE readRange{};
			m_vertexBuffers[frameIndex]->Map(0, &readRange, reinterpret_cast<void**>(&m_mappedVertices[frameIndex]));
		}

		m_gpuMemoryCounter = &gpuMemoryCounter;
		m_gpuMemoryCounter->Add(core::enMemoryCategory_Other, m_gpuMemorySize);

		m_pendingVertices.reserve(MAX_VERTEX_COUNT);
		return true;
	}


	void DebugLineRenderer::AddLine(const core::Vector3& start, const core::Vector3& end, const core::Vector3& color)
	{
		// 毎フレーム確保し直さないよう、最初に取った分を超えたら捨てる
		if (m_pendingVertices.size() >= MAX_VERTEX_COUNT) return;

		m_pendingVertices.push_back(LineVertex{ start, color });
		m_pendingVertices.push_back(LineVertex{ end, color });
	}


	void DebugLineRenderer::Render(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const core::Matrix& viewProjection)
	{
		if (m_pendingVertices.empty()) return;

		const UINT vertexCount = static_cast<UINT>(m_pendingVertices.size());
		std::memcpy(m_mappedVertices[frameIndex], m_pendingVertices.data(), sizeof(LineVertex) * vertexCount);
		m_pendingVertices.clear();

		D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
		vertexBufferView.BufferLocation = m_vertexBuffers[frameIndex]->GetGPUVirtualAddress();
		vertexBufferView.SizeInBytes    = sizeof(LineVertex) * vertexCount;
		vertexBufferView.StrideInBytes  = sizeof(LineVertex);

		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());
		commandList->SetPipelineState(m_pipelineState.GetPipelineState());
		commandList->SetGraphicsRoot32BitConstants(0, VIEW_PROJECTION_VALUE_COUNT, &viewProjection.elements, 0);
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_LINELIST);
		commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
		commandList->DrawInstanced(vertexCount, 1, 0, 0);
	}

#else

	bool DebugLineRenderer::Initialize(ID3D12Device*, core::MemoryCounter&) { return true; }
	void DebugLineRenderer::AddLine(const core::Vector3&, const core::Vector3&, const core::Vector3&) {}
	void DebugLineRenderer::Render(ID3D12GraphicsCommandList*, UINT, const core::Matrix&) {}

#endif // FANG_DEBUG_OR_PROFILE
} // namespace fangEngine::render
