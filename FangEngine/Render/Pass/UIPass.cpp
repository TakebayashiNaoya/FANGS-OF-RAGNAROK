/**
 * @file UIPass.cpp
 * @brief UIのQuadをバックバッファへ描くパスの実装
 */
#include "UIPass.h"

#include "Core/Log.h"

#include "Resource/Texture/Texture.h"
#include "Render/Scene/FrameData.h"
#include "Render/Scene/FrameTargets.h"
#include "Render/UI/UIDrawList.h"


namespace fangEngine::render
{
	namespace
	{
		// シェーダーのファイル名
		constexpr const wchar_t*	VERTEX_SHADER_FILE_NAME			= L"UIVertexShader.cso";
		constexpr const wchar_t*	SOLID_PIXEL_SHADER_FILE_NAME	= L"UISolidPixelShader.cso";
		constexpr const wchar_t*	IMAGE_PIXEL_SHADER_FILE_NAME	= L"UIImagePixelShader.cso";

		constexpr UINT MAX_VERTEX_COUNT = UIPass::MAX_QUAD_COUNT * UI_VERTEX_COUNT_PER_QUAD;

		const D3D12_INPUT_ELEMENT_DESC INPUT_ELEMENT_DESCS[] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		};

		// ルートパラメータの番号
		enum EnRootParameter : UINT
		{
			enRootParameter_Texture,	// t0：Quadの画像
			enRootParameter_Num
		};
	} // namespace


	UIPass::UIPass(core::Memory& memory)
		: m_vertexShader(memory, core::enMemoryCategory_Render)
		, m_solidPixelShader(memory, core::enMemoryCategory_Render)
		, m_imagePixelShader(memory, core::enMemoryCategory_Render)
		, m_batches(memory, core::enMemoryCategory_Render, "UIPass")
	{
	}


	void UIPass::Initialize(RenderContext& renderContext)
	{
		ID3D12Device* device = renderContext.GetDevice();

		// シェーダーを読む
		m_vertexShader.Load(VERTEX_SHADER_FILE_NAME);
		m_solidPixelShader.Load(SOLID_PIXEL_SHADER_FILE_NAME);
		m_imagePixelShader.Load(IMAGE_PIXEL_SHADER_FILE_NAME);

		// ルートシグネチャを作る
		D3D12_DESCRIPTOR_RANGE textureDescriptorRange{};
		textureDescriptorRange.RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		textureDescriptorRange.NumDescriptors                    = 1;
		textureDescriptorRange.BaseShaderRegister                = 0;
		textureDescriptorRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

		D3D12_ROOT_PARAMETER rootParameters[enRootParameter_Num]{};
		rootParameters[enRootParameter_Texture].ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		rootParameters[enRootParameter_Texture].DescriptorTable.NumDescriptorRanges = 1;
		rootParameters[enRootParameter_Texture].DescriptorTable.pDescriptorRanges   = &textureDescriptorRange;
		rootParameters[enRootParameter_Texture].ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;

		// UIは画面に正対して描くため、異方性は要らない。端の外を取りに行かないようClampにする
		D3D12_STATIC_SAMPLER_DESC staticSamplerDesc{};
		staticSamplerDesc.Filter           = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		staticSamplerDesc.AddressU         = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		staticSamplerDesc.AddressV         = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		staticSamplerDesc.AddressW         = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		staticSamplerDesc.ComparisonFunc   = D3D12_COMPARISON_FUNC_NEVER;
		staticSamplerDesc.MaxLOD           = D3D12_FLOAT32_MAX;
		staticSamplerDesc.ShaderRegister   = 0;
		staticSamplerDesc.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
		rootSignatureDesc.Flags             = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
		rootSignatureDesc.NumParameters     = _countof(rootParameters);
		rootSignatureDesc.pParameters       = rootParameters;
		rootSignatureDesc.NumStaticSamplers = 1;
		rootSignatureDesc.pStaticSamplers   = &staticSamplerDesc;
		m_rootSignature.Initialize(device, rootSignatureDesc);

		// パイプラインステートを作る。単色と画像で違うのはピクセルシェーダーだけ
		D3D12_RENDER_TARGET_BLEND_DESC blendDesc{};
		blendDesc.BlendEnable           = TRUE;
		blendDesc.SrcBlend              = D3D12_BLEND_SRC_ALPHA;
		blendDesc.DestBlend             = D3D12_BLEND_INV_SRC_ALPHA;
		blendDesc.BlendOp               = D3D12_BLEND_OP_ADD;
		blendDesc.SrcBlendAlpha         = D3D12_BLEND_ONE;
		blendDesc.DestBlendAlpha        = D3D12_BLEND_INV_SRC_ALPHA;
		blendDesc.BlendOpAlpha          = D3D12_BLEND_OP_ADD;
		blendDesc.LogicOp               = D3D12_LOGIC_OP_NOOP;
		blendDesc.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

		D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc{};
		pipelineStateDesc.pRootSignature                  = m_rootSignature.GetRootSignature();
		pipelineStateDesc.VS                              = m_vertexShader.GetByteCode();
		pipelineStateDesc.BlendState.RenderTarget[0]      = blendDesc;
		pipelineStateDesc.SampleMask                      = UINT_MAX;
		pipelineStateDesc.RasterizerState.FillMode        = D3D12_FILL_MODE_SOLID;
		pipelineStateDesc.RasterizerState.CullMode        = D3D12_CULL_MODE_NONE;
		pipelineStateDesc.RasterizerState.DepthClipEnable = TRUE;
		pipelineStateDesc.DepthStencilState.DepthEnable   = FALSE; // UIはモデルの奥行きに関係なく手前に出す
		pipelineStateDesc.InputLayout                     = { INPUT_ELEMENT_DESCS, _countof(INPUT_ELEMENT_DESCS) };
		pipelineStateDesc.PrimitiveTopologyType           = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		pipelineStateDesc.NumRenderTargets                = 1;
		pipelineStateDesc.RTVFormats[0]                   = RenderContext::RENDER_TARGET_FORMAT;
		pipelineStateDesc.DSVFormat                       = DXGI_FORMAT_UNKNOWN; // 深度を比べないため、DSVは付けない
		pipelineStateDesc.SampleDesc.Count                = 1;

		pipelineStateDesc.PS = m_solidPixelShader.GetByteCode();
		m_solidPipelineState.Initialize(device, pipelineStateDesc);
		pipelineStateDesc.PS = m_imagePixelShader.GetByteCode();
		m_imagePipelineState.Initialize(device, pipelineStateDesc);

		// フレームごとの頂点バッファを作る
		D3D12_RESOURCE_DESC resourceDesc{};
		resourceDesc.Dimension        = D3D12_RESOURCE_DIMENSION_BUFFER;
		resourceDesc.Width            = sizeof(UIVertex) * MAX_VERTEX_COUNT;
		resourceDesc.Height           = 1;
		resourceDesc.DepthOrArraySize = 1;
		resourceDesc.MipLevels        = 1;
		resourceDesc.Format           = DXGI_FORMAT_UNKNOWN;
		resourceDesc.SampleDesc.Count = 1;
		resourceDesc.Layout           = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		for (UINT frameIndex = 0; frameIndex < RenderContext::RENDER_TARGET_COUNT; ++frameIndex)
		{
			HRESULT result = renderContext.CreateResource(core::enMemoryCategory_Render, D3D12_HEAP_TYPE_UPLOAD, resourceDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, m_vertexBuffers[frameIndex]);
			core::FatalIfFailed(result, L"UIの頂点バッファの作成に失敗しました。");

			// Mapしたまま持ち、毎フレーム書く
			D3D12_RANGE readRange{};
			m_vertexBuffers[frameIndex].Get()->Map(0, &readRange, reinterpret_cast<void**>(&m_mappedVertices[frameIndex]));
		}

		m_batches.reserve(MAX_QUAD_COUNT);
	}


	void UIPass::Render(RenderContext& renderContext, FrameTargets& frameTargets, const FrameData& frameData)
	{
		const core::Vector<UIQuad>& quads = frameData.uiDrawList->GetQuads();
		if (quads.empty()) return;

		// 黙って描かずにいると、レイアウトの書き過ぎに気づけない
		if (quads.size() > MAX_QUAD_COUNT) {
			core::Fatal(L"UIのQuadが上限を超えました。レイアウトを見直してください。");
		}

		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT frameIndex = renderContext.GetBackBufferIndex();

		// outputTargetを描き先にする
		frameTargets.outputTarget->Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		const D3D12_CPU_DESCRIPTOR_HANDLE outputRTVHandle = frameTargets.outputTarget->GetRTVHandle();
		commandList->OMSetRenderTargets(1, &outputRTVHandle, FALSE, nullptr);
		renderContext.SetBackBufferViewport();

		// 頂点とドローの切れ目を作る
		BuildUIVertices(quads, renderContext.GetBackBufferWidth(), renderContext.GetBackBufferHeight(), m_mappedVertices[frameIndex]);
		BuildUIBatches(quads, m_batches);

		D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
		vertexBufferView.BufferLocation = m_vertexBuffers[frameIndex].Get()->GetGPUVirtualAddress();
		vertexBufferView.SizeInBytes    = static_cast<UINT>(sizeof(UIVertex) * quads.size() * UI_VERTEX_COUNT_PER_QUAD);
		vertexBufferView.StrideInBytes  = sizeof(UIVertex);

		// ルートシグネチャをセットする。パイプラインステートはQuadの種類で替える
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());

		// ヒープをセットする
		ID3D12DescriptorHeap* descriptorHeaps[] = { renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);

		// 並べた順に描く
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
		for (const UIBatch& batch : m_batches)
		{
			commandList->SetPipelineState(GetPipelineState(batch.type).GetPipelineState());
			if (batch.texture != nullptr) {
				commandList->SetGraphicsRootDescriptorTable(enRootParameter_Texture, batch.texture->GetGpuHandle());
			}
			commandList->DrawInstanced(batch.vertexCount, 1, batch.startVertex, 0);
		}
	}


	const PipelineState& UIPass::GetPipelineState(EnUIQuadType type) const
	{
		switch (type)
		{
		case enUIQuadType_Solid:
			return m_solidPipelineState;
		case enUIQuadType_Image:
			return m_imagePipelineState;
		default:
			core::Fatal(L"このQuadの種類を描くPSOがありません。");
		}
	}
} // namespace fangEngine::render
