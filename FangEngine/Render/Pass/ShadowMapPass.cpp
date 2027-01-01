/**
 * @file ShadowMapPass.cpp
 * @brief 影を落とす物を太陽から見て、シャドウマップに描くパスの実装
 */
#include "ShadowMapPass.h"

#include <cstddef>
#include <cstdint>

#include "Render/RenderContext.h"

#include "Resource/Model/Model.h"
#include "Render/Scene/FrameData.h"
#include "Render/Scene/FrameTargets.h"
#include "Render/Scene/ModelDrawer.h"
#include "Render/Scene/RenderPath.h"
#include "Render/Scene/Shadow/ShadowCascade.h"


namespace fangEngine::render
{
	namespace
	{
		// シェーダーのファイル名
		constexpr const wchar_t*	VERTEX_SHADER_FILE_NAME			= L"ShadowMapVertexShader.cso";
		constexpr const wchar_t*	SKINNED_VERTEX_SHADER_FILE_NAME	= L"SkinnedShadowMapVertexShader.cso";
		constexpr const wchar_t*	PIXEL_SHADER_FILE_NAME			= L"ShadowMapPixelShader.cso";

		// 影を薄くし始めるのは、影の距離の9割から
		constexpr float	SHADOW_FADE_START_RATE	= 0.9f;

		// ルートパラメータの番号
		enum EnRootParameter : UINT
		{
			enRootParameter_ObjectConstants,		// b0：物ごとの行列（頂点シェーダー）
			enRootParameter_LightViewProjection,	// b1：カスケードのライトの行列（頂点シェーダー）
			enRootParameter_BoneMatrices,			// b3：骨の行列（頂点シェーダー）
			enRootParameter_AlphaTexture,			// t1：透明度のテクスチャ
			enRootParameter_Num
		};

		// 位置と、透明度を読む2つ目のUVだけを読む。
		const D3D12_INPUT_ELEMENT_DESC INPUT_ELEMENT_DESCS[] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(resource::ModelVertex, position), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT,    0, offsetof(resource::ModelVertex, secondUv), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		};

		// 骨のあるモデルは、骨の番号と重みを2つ目の頂点バッファ（スロット1）から読む。
		const D3D12_INPUT_ELEMENT_DESC SKINNED_INPUT_ELEMENT_DESCS[] =
		{
			{ "POSITION",     0, DXGI_FORMAT_R32G32B32_FLOAT,    0, offsetof(resource::ModelVertex, position),   D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD",     1, DXGI_FORMAT_R32G32_FLOAT,       0, offsetof(resource::ModelVertex, secondUv),   D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT,      1, offsetof(resource::SkinVertex, boneIndices), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "BLENDWEIGHT",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, offsetof(resource::SkinVertex, boneWeights), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		};

		constexpr UINT	MATRIX_VALUE_COUNT	= sizeof(core::Matrix) / sizeof(std::uint32_t);
	}


	void ShadowMapPass::Initialize(RenderContext& renderContext)
	{
		ID3D12Device* device = renderContext.GetDevice();

		// シェーダーを読む
		m_vertexShader.Load(VERTEX_SHADER_FILE_NAME);
		m_skinnedVertexShader.Load(SKINNED_VERTEX_SHADER_FILE_NAME);
		m_pixelShader.Load(PIXEL_SHADER_FILE_NAME);

		// ルートシグネチャを作る
		// 透明度のテクスチャを使うための設定を作る
		D3D12_DESCRIPTOR_RANGE alphaTextureDescriptorRange{};
		alphaTextureDescriptorRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		alphaTextureDescriptorRange.NumDescriptors = 1;
		alphaTextureDescriptorRange.BaseShaderRegister = 1; // t1
		alphaTextureDescriptorRange.RegisterSpace = 0;
		alphaTextureDescriptorRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

		// レジスタの番号は、同じ値を読むModelDrawerとそろえる。
		D3D12_ROOT_PARAMETER rootParameters[enRootParameter_Num]{};
		// b0：物ごとの行列（頂点シェーダー）
		rootParameters[enRootParameter_ObjectConstants].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
		rootParameters[enRootParameter_ObjectConstants].Descriptor.ShaderRegister = 0;
		rootParameters[enRootParameter_ObjectConstants].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
		// b1：カスケードのライトの行列（頂点シェーダー）
		rootParameters[enRootParameter_LightViewProjection].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		rootParameters[enRootParameter_LightViewProjection].Constants.ShaderRegister = 1;
		rootParameters[enRootParameter_LightViewProjection].Constants.Num32BitValues = MATRIX_VALUE_COUNT;
		rootParameters[enRootParameter_LightViewProjection].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
		// b3：骨の行列（頂点シェーダー）
		rootParameters[enRootParameter_BoneMatrices].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
		rootParameters[enRootParameter_BoneMatrices].Descriptor.ShaderRegister = 3;
		rootParameters[enRootParameter_BoneMatrices].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
		// t1：透明度のテクスチャ（ピクセルシェーダー）
		rootParameters[enRootParameter_AlphaTexture].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		rootParameters[enRootParameter_AlphaTexture].DescriptorTable.NumDescriptorRanges = 1;
		rootParameters[enRootParameter_AlphaTexture].DescriptorTable.pDescriptorRanges = &alphaTextureDescriptorRange;
		rootParameters[enRootParameter_AlphaTexture].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		// 毛を抜くだけのため、ミップを使う線形で足りる。
		D3D12_STATIC_SAMPLER_DESC staticSamplerDesc{};
		staticSamplerDesc.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		staticSamplerDesc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		staticSamplerDesc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		staticSamplerDesc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		staticSamplerDesc.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
		staticSamplerDesc.MaxLOD = D3D12_FLOAT32_MAX;
		staticSamplerDesc.ShaderRegister = 0; // s0
		staticSamplerDesc.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
		rootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
		rootSignatureDesc.NumParameters = _countof(rootParameters);
		rootSignatureDesc.pParameters = rootParameters;
		rootSignatureDesc.NumStaticSamplers = 1;
		rootSignatureDesc.pStaticSamplers = &staticSamplerDesc;
		m_rootSignature.Initialize(device, rootSignatureDesc);

		// パイプラインステートを作る
		// 色は書かず、深度だけを書く。
		D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc{};
		pipelineStateDesc.pRootSignature = m_rootSignature.GetRootSignature();
		pipelineStateDesc.VS = m_vertexShader.GetByteCode();
		pipelineStateDesc.SampleMask = UINT_MAX;
		pipelineStateDesc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
		pipelineStateDesc.RasterizerState.CullMode = D3D12_CULL_MODE_BACK;
		pipelineStateDesc.RasterizerState.SlopeScaledDepthBias = SLOPE_SCALED_DEPTH_BIAS;
		pipelineStateDesc.RasterizerState.DepthClipEnable = FALSE; // 球よりライト側の物を切らず、深度0に押し付けて描くため。
		pipelineStateDesc.DepthStencilState.DepthEnable = TRUE;
		pipelineStateDesc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
		pipelineStateDesc.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
		pipelineStateDesc.InputLayout = { INPUT_ELEMENT_DESCS, _countof(INPUT_ELEMENT_DESCS) };
		pipelineStateDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		pipelineStateDesc.NumRenderTargets = 0;
		pipelineStateDesc.DSVFormat = SHADOW_MAP_FORMAT;
		pipelineStateDesc.SampleDesc.Count = 1;
		m_pipelineStates.standard.Initialize(device, pipelineStateDesc);

		// 毛は透明度で抜き、裏から見ても影が抜けないよう裏面も描く。
		pipelineStateDesc.PS = m_pixelShader.GetByteCode();
		pipelineStateDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
		m_pipelineStates.doubleSided.Initialize(device, pipelineStateDesc);

		// 骨のあるモデルは、頂点シェーダーと頂点の読み方だけを替える。
		pipelineStateDesc.VS = m_skinnedVertexShader.GetByteCode();
		pipelineStateDesc.InputLayout = { SKINNED_INPUT_ELEMENT_DESCS, _countof(SKINNED_INPUT_ELEMENT_DESCS) };
		m_pipelineStates.skinnedDoubleSided.Initialize(device, pipelineStateDesc);
		pipelineStateDesc.PS = D3D12_SHADER_BYTECODE{};
		pipelineStateDesc.RasterizerState.CullMode = D3D12_CULL_MODE_BACK;
		m_pipelineStates.skinned.Initialize(device, pipelineStateDesc);

		// 定数バッファとシャドウマップを作る
		m_constantBuffer.Initialize(renderContext, core::enMemoryCategory_Render);
		// シャドウマップは描く前に必ず切り替えるため、読む状態で作る。
		DepthTargetDesc shadowMapDesc{};
		shadowMapDesc.format = SHADOW_MAP_FORMAT;
		shadowMapDesc.width = SHADOW_MAP_SIZE;
		shadowMapDesc.height = SHADOW_MAP_SIZE;
		shadowMapDesc.sliceCount = SHADOW_CASCADE_COUNT;
		shadowMapDesc.srvDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
		shadowMapDesc.initialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
		shadowMapDesc.firstDSVSlot = enDSVSlot_ShadowMap0;
		shadowMapDesc.srvSlot = enSRVSlot_ShadowMap;
		m_shadowMapTarget.Create(renderContext, shadowMapDesc);
	}


	void ShadowMapPass::UpdateConstants(const RenderContext& renderContext, const FrameData& frameData)
	{
		const RenderView& renderView = *frameData.renderView;
		const CameraData& camera = renderView.GetCamera();
		const core::Vector3 cameraForward = core::Normalize(camera.target - camera.position);
		const auto farDistances = CalculateCascadeFarDistances(camera.nearClip, m_settings.shadowDistance, SHADOW_CASCADE_COUNT, m_settings.logarithmicSplitRatio);

		ShadowConstants shadowConstants{};
		float normalOffsets[MAX_SHADOW_CASCADE_COUNT]{};
		float nearDistance = camera.nearClip;
		for (std::uint32_t cascadeIndex = 0; cascadeIndex < SHADOW_CASCADE_COUNT; ++cascadeIndex) {
			// 区間を囲む球を、カメラの前の向きに置く
			const FrustumSphere sphere = CalculateFrustumSphere(nearDistance, farDistances[cascadeIndex], camera.verticalFieldOfView, renderView.GetAspectRatio());
			const core::Vector3 sphereCenter = camera.position + cameraForward * sphere.centerDistance;
			const LightViewProjection lightViewProjection = CalculateLightViewProjection(frameData.sceneLight->directionLight.direction, sphereCenter, sphere.radius, SHADOW_MAP_SIZE);

			m_lightViewProjections[cascadeIndex] = lightViewProjection.viewProjection;
			shadowConstants.lightViewProjections[cascadeIndex] = lightViewProjection.viewProjection;
			normalOffsets[cascadeIndex] = m_settings.normalOffsetTexels * lightViewProjection.texelWorldSize;
			nearDistance = farDistances[cascadeIndex];
		}

		shadowConstants.normalOffsets = core::Vector4{ normalOffsets[0], normalOffsets[1], normalOffsets[2], normalOffsets[3] };
		shadowConstants.cascadeCount = m_settings.isEnabled ? SHADOW_CASCADE_COUNT : 0;
		shadowConstants.shadowFilter = static_cast<std::uint32_t>(m_settings.filter);
		shadowConstants.shadowMapTexelSize = 1.0f / static_cast<float>(SHADOW_MAP_SIZE);
		shadowConstants.blendBandRatio = m_settings.blendBandRatio;
		shadowConstants.shadowFadeStartDistance = m_settings.shadowDistance * SHADOW_FADE_START_RATE;
		shadowConstants.shadowDistance = m_settings.shadowDistance;
		shadowConstants.isCascadeColorVisible = m_settings.isCascadeColorVisible ? 1 : 0;
		m_constantBuffer.Copy(renderContext.GetBackBufferIndex(), shadowConstants);
	}


	void ShadowMapPass::Render(RenderContext& renderContext, FrameTargets&, const FrameData& frameData)
	{
		if (m_settings.isEnabled == false) return;

		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT frameIndex = renderContext.GetBackBufferIndex();
		const ModelDrawer& modelDrawer = *frameData.modelDrawer;

		// ルートシグネチャとヒープをセットする
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());
		ID3D12DescriptorHeap* descriptorHeaps[] = { renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap() };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// シャドウマップの大きさに描く
		const D3D12_VIEWPORT viewport{ 0.0f, 0.0f, static_cast<float>(SHADOW_MAP_SIZE), static_cast<float>(SHADOW_MAP_SIZE), 0.0f, 1.0f };
		const D3D12_RECT scissorRectangle{ 0, 0, static_cast<LONG>(SHADOW_MAP_SIZE), static_cast<LONG>(SHADOW_MAP_SIZE) };
		commandList->RSSetViewports(1, &viewport);
		commandList->RSSetScissorRects(1, &scissorRectangle);

		m_shadowMapTarget.Transition(commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

		const auto& renderObjects = frameData.renderScene->GetRenderObjects();
		for (std::uint32_t cascadeIndex = 0; cascadeIndex < SHADOW_CASCADE_COUNT; ++cascadeIndex) {
			// カスケードのスライスを消して描き先にする
			const D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = m_shadowMapTarget.GetDSVHandle(cascadeIndex);
			commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
			commandList->OMSetRenderTargets(0, nullptr, FALSE, &dsvHandle);
			commandList->SetGraphicsRoot32BitConstants(enRootParameter_LightViewProjection, MATRIX_VALUE_COUNT, &m_lightViewProjections[cascadeIndex], 0);

			// カスケードごとに物を絞らず、影を落とす物を全部描く。
			for (RenderObjectId renderObjectId = 0; renderObjectId < RenderScene::MAX_RENDER_OBJECT_COUNT; ++renderObjectId) {
				if (renderObjects.IsAllocated(renderObjectId) == false) continue;
				const RenderObject& renderObject = renderObjects[renderObjectId];

				const bool skinned = renderObject.boneMatricesId != RenderScene::INVALID_BONE_MATRICES_ID;
				commandList->SetGraphicsRootConstantBufferView(enRootParameter_ObjectConstants, modelDrawer.GetObjectConstantBufferAddress(frameIndex, renderObjectId));
				if (skinned) {
					commandList->SetGraphicsRootConstantBufferView(enRootParameter_BoneMatrices, modelDrawer.GetBoneMatricesConstantBufferAddress(frameIndex, renderObject.boneMatricesId));
				}

				for (const resource::Mesh& mesh : renderObject.model->GetMeshes()) {
					if (IsShadowCaster(SelectRenderPath(renderObject.isVisible, mesh.alphaMode, renderObject.isForwardRendering)) == false) continue;

					// MASKのメッシュは透明度で抜くため、テクスチャをセットする。
					const bool doubleSided = mesh.alphaMode == resource::AlphaMode::Mask;
					if (doubleSided) {
						commandList->SetGraphicsRootDescriptorTable(enRootParameter_AlphaTexture, mesh.alphaTexture->GetGpuHandle());
					}
					const PipelineState& pipelineState = skinned
						? (doubleSided ? m_pipelineStates.skinnedDoubleSided : m_pipelineStates.skinned)
						: (doubleSided ? m_pipelineStates.doubleSided : m_pipelineStates.standard);
					commandList->SetPipelineState(pipelineState.GetPipelineState());

					// 頂点バッファをセットして描く
					// 骨のあるモデルは、骨の番号と重みをスロット1に足す。
					if (skinned) {
						const D3D12_VERTEX_BUFFER_VIEW views[] = { mesh.vertexBuffer.GetView(), mesh.skinVertexBuffer.GetView() };
						commandList->IASetVertexBuffers(0, _countof(views), views);
					}
					else {
						commandList->IASetVertexBuffers(0, 1, &mesh.vertexBuffer.GetView());
					}
					commandList->IASetIndexBuffer(&mesh.indexBuffer.GetView());
					commandList->DrawIndexedInstanced(mesh.indexCount, 1, 0, 0, 0);
				}
			}
		}

		m_shadowMapTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	}
} // namespace fangEngine::render
