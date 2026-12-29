/**
 * @file ModelPass.cpp
 * @brief モデルを描くパス
 */
#include "ModelPass.h"

#include <cstddef>
#include <cstdint>
#include <span>

#include "Render/RenderContext.h"

#include "Resource/Model/Model.h"
#include "Render/Scene/RenderPath.h"
#include "Render/Scene/GBuffer.h"


namespace fangEngine::render
{
	namespace
	{
		// シェーダーのファイル名
		constexpr const wchar_t*	VERTEX_SHADER_FILE_NAME			= L"ModelVertexShader.cso";
		constexpr const wchar_t*	SKINNED_VERTEX_SHADER_FILE_NAME	= L"SkinnedModelVertexShader.cso";
		constexpr const wchar_t*	FORWARD_PIXEL_SHADER_FILE_NAME	= L"ForwardPixelShader.cso";
		constexpr const wchar_t*	GBUFFER_PIXEL_SHADER_FILE_NAME	= L"RenderToGBufferPixelShader.cso";

		// ルートパラメータの番号
		enum EnRootParameter : UINT
		{
			enRootParameter_ObjectConstants,	// b0：物ごとの行列（頂点シェーダー）
			enRootParameter_MaterialConstants,	// b1：マテリアルの値（ピクセルシェーダー）
			enRootParameter_LightConstants,		// b2：シーンの光（ピクセルシェーダー）
			enRootParameter_BaseColorTexture,	// t0：ベースカラーのテクスチャ
			enRootParameter_AlphaTexture,		// t1：透明度のテクスチャ
			enRootParameter_NormalTexture,		// t2：法線のテクスチャ
			enRootParameter_BoneMatrices,		// b3：骨の行列（頂点シェーダー）
			enRootParameter_MetallicRoughnessTexture,	// t3：metallicRoughnessのテクスチャ
			enRootParameter_Num
		};

		// 頂点の位置、法線、UV、2つ目のUV、接線の読み方を決める
		const D3D12_INPUT_ELEMENT_DESC INPUT_ELEMENT_DESCS[] =
		{
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0, offsetof(resource::ModelVertex, position), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT,    0, offsetof(resource::ModelVertex, normal),   D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, offsetof(resource::ModelVertex, uv),       D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT,       0, offsetof(resource::ModelVertex, secondUv), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TANGENT",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(resource::ModelVertex, tangent),  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		};

		// 骨のあるモデルは、骨の番号と重みを2つ目の頂点バッファ（スロット1）から読む
		const D3D12_INPUT_ELEMENT_DESC SKINNED_INPUT_ELEMENT_DESCS[] =
		{
			{ "POSITION",     0, DXGI_FORMAT_R32G32B32_FLOAT,    0, offsetof(resource::ModelVertex, position),   D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "NORMAL",       0, DXGI_FORMAT_R32G32B32_FLOAT,    0, offsetof(resource::ModelVertex, normal),     D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD",     0, DXGI_FORMAT_R32G32_FLOAT,       0, offsetof(resource::ModelVertex, uv),         D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD",     1, DXGI_FORMAT_R32G32_FLOAT,       0, offsetof(resource::ModelVertex, secondUv),   D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TANGENT",      0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(resource::ModelVertex, tangent),    D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT,      1, offsetof(resource::SkinVertex, boneIndices), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "BLENDWEIGHT",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, offsetof(resource::SkinVertex, boneWeights), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		};

		// メッシュごとのマテリアルの値(b1)。小さいため、定数バッファではなくルート定数で渡す
		struct MaterialConstants
		{
			core::Vector4	baseColor;			// ベースカラーの係数
			float			metallic;			// 金属らしさの係数
			float			roughness;			// 表面の粗さの係数
			float			metallicOffset;		// 物ごとに金属らしさへ足す値
			float			roughnessOffset;	// 物ごとに表面の粗さへ足す値
		};
		static_assert(sizeof(MaterialConstants) == sizeof(std::uint32_t) * 8);
	}


	void ModelPass::Initialize(RenderContext& renderContext)
	{
		ID3D12Device* device = renderContext.GetDevice();

		// シェーダーを読む
		m_vertexShader.Load(VERTEX_SHADER_FILE_NAME);
		m_skinnedVertexShader.Load(SKINNED_VERTEX_SHADER_FILE_NAME);
		m_forwardPixelShader.Load(FORWARD_PIXEL_SHADER_FILE_NAME);
		m_gBufferPixelShader.Load(GBUFFER_PIXEL_SHADER_FILE_NAME);

		// ルートシグネチャを作る
		// ベースカラーのテクスチャを使うための設定を作る
		D3D12_DESCRIPTOR_RANGE baseColorTextureDescriptorRange{};
		baseColorTextureDescriptorRange.RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;      // SRVを使う
		baseColorTextureDescriptorRange.NumDescriptors                    = 1;                                    // 1つ使う
		baseColorTextureDescriptorRange.BaseShaderRegister                = 0;                                    // t0
		baseColorTextureDescriptorRange.RegisterSpace                     = 0;                                    // レジスタの空間の番号
		baseColorTextureDescriptorRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND; // テーブルの最後に追加

		// アルファのテクスチャを使うための設定を作る
		D3D12_DESCRIPTOR_RANGE alphaTextureDescriptorRange{};
		alphaTextureDescriptorRange.RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;      // SRVを使う
		alphaTextureDescriptorRange.NumDescriptors                    = 1;                                    // 1つ使う
		alphaTextureDescriptorRange.BaseShaderRegister                = 1;                                    // t1
		alphaTextureDescriptorRange.RegisterSpace                     = 0;                                    // レジスタの空間の番号
		alphaTextureDescriptorRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND; // テーブルの最後に追加

		// 法線のテクスチャを使うための設定を作る
		D3D12_DESCRIPTOR_RANGE normalTextureDescriptorRange{};
		normalTextureDescriptorRange.RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;      // SRVを使う
		normalTextureDescriptorRange.NumDescriptors                    = 1;                                    // 1つ使う
		normalTextureDescriptorRange.BaseShaderRegister                = 2;                                    // t2
		normalTextureDescriptorRange.RegisterSpace                     = 0;                                    // レジスタの空間の番号
		normalTextureDescriptorRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND; // テーブルの最後に追加

		// metallicRoughnessのテクスチャを使うための設定を作る
		D3D12_DESCRIPTOR_RANGE metallicRoughnessTextureDescriptorRange{};
		metallicRoughnessTextureDescriptorRange.RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;      // SRVを使う
		metallicRoughnessTextureDescriptorRange.NumDescriptors                    = 1;                                    // 1つ使う
		metallicRoughnessTextureDescriptorRange.BaseShaderRegister                = 3;                                    // t3
		metallicRoughnessTextureDescriptorRange.RegisterSpace                     = 0;                                    // レジスタの空間の番号
		metallicRoughnessTextureDescriptorRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND; // テーブルの最後に追加

		// ルートパラメータを作る
		D3D12_ROOT_PARAMETER rootParameters[enRootParameter_Num]{};
		// b0：物ごとの行列（頂点シェーダー）
		rootParameters[enRootParameter_ObjectConstants].ParameterType             = D3D12_ROOT_PARAMETER_TYPE_CBV;  // 定数バッファを使う
		rootParameters[enRootParameter_ObjectConstants].Descriptor.ShaderRegister = 0;                              // b0
		rootParameters[enRootParameter_ObjectConstants].Descriptor.RegisterSpace  = 0;                              // レジスタの空間の番号
		rootParameters[enRootParameter_ObjectConstants].ShaderVisibility          = D3D12_SHADER_VISIBILITY_VERTEX; // 頂点シェーダーで使う
		// b1：マテリアルの値（ピクセルシェーダー）
		rootParameters[enRootParameter_MaterialConstants].ParameterType            = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;           // 32ビットの定数を使う
		rootParameters[enRootParameter_MaterialConstants].Constants.ShaderRegister = 1;                                                   // b1
		rootParameters[enRootParameter_MaterialConstants].Constants.RegisterSpace  = 0;                                                   // レジスタの空間の番号
		rootParameters[enRootParameter_MaterialConstants].Constants.Num32BitValues = sizeof(MaterialConstants) / sizeof(std::uint32_t); // 8つ使う
		rootParameters[enRootParameter_MaterialConstants].ShaderVisibility         = D3D12_SHADER_VISIBILITY_PIXEL;                       // ピクセルシェーダーで使う
		// b2：シーンの光（ピクセルシェーダー）
		rootParameters[enRootParameter_LightConstants].ParameterType             = D3D12_ROOT_PARAMETER_TYPE_CBV; // 定数バッファを使う
		rootParameters[enRootParameter_LightConstants].Descriptor.ShaderRegister = 2;                             // b2
		rootParameters[enRootParameter_LightConstants].Descriptor.RegisterSpace  = 0;                             // レジスタの空間の番号
		rootParameters[enRootParameter_LightConstants].ShaderVisibility          = D3D12_SHADER_VISIBILITY_PIXEL; // ピクセルシェーダーで使う
		// t0：ベースカラーのテクスチャ（ピクセルシェーダー）
		rootParameters[enRootParameter_BaseColorTexture].ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; // ディスクリプタテーブルを使う
		rootParameters[enRootParameter_BaseColorTexture].DescriptorTable.NumDescriptorRanges = 1;                                          // 1つ使う
		rootParameters[enRootParameter_BaseColorTexture].DescriptorTable.pDescriptorRanges   = &baseColorTextureDescriptorRange;           // ベースカラーのテクスチャを使う
		rootParameters[enRootParameter_BaseColorTexture].ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;              // ピクセルシェーダーで使う
		// t1：透明度のテクスチャ（ピクセルシェーダー）
		rootParameters[enRootParameter_AlphaTexture].ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; // ディスクリプタテーブルを使う
		rootParameters[enRootParameter_AlphaTexture].DescriptorTable.NumDescriptorRanges = 1;                                          // 1つ使う
		rootParameters[enRootParameter_AlphaTexture].DescriptorTable.pDescriptorRanges   = &alphaTextureDescriptorRange;               // アルファのテクスチャを使う
		rootParameters[enRootParameter_AlphaTexture].ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;              // ピクセルシェーダーで使う
		// t2：法線のテクスチャ（ピクセルシェーダー）
		rootParameters[enRootParameter_NormalTexture].ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; // ディスクリプタテーブルを使う
		rootParameters[enRootParameter_NormalTexture].DescriptorTable.NumDescriptorRanges = 1;                                          // 1つ使う
		rootParameters[enRootParameter_NormalTexture].DescriptorTable.pDescriptorRanges   = &normalTextureDescriptorRange;              // 法線のテクスチャを使う
		rootParameters[enRootParameter_NormalTexture].ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;              // ピクセルシェーダーで使う
		// b3：骨の行列（頂点シェーダー）
		rootParameters[enRootParameter_BoneMatrices].ParameterType             = D3D12_ROOT_PARAMETER_TYPE_CBV;  // 定数バッファを使う
		rootParameters[enRootParameter_BoneMatrices].Descriptor.ShaderRegister = 3;                              // b3
		rootParameters[enRootParameter_BoneMatrices].Descriptor.RegisterSpace  = 0;                              // レジスタの空間の番号
		rootParameters[enRootParameter_BoneMatrices].ShaderVisibility          = D3D12_SHADER_VISIBILITY_VERTEX; // 頂点シェーダーで使う
		// t3：metallicRoughnessのテクスチャ（ピクセルシェーダー）
		rootParameters[enRootParameter_MetallicRoughnessTexture].ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; // ディスクリプタテーブルを使う
		rootParameters[enRootParameter_MetallicRoughnessTexture].DescriptorTable.NumDescriptorRanges = 1;                                          // 1つ使う
		rootParameters[enRootParameter_MetallicRoughnessTexture].DescriptorTable.pDescriptorRanges   = &metallicRoughnessTextureDescriptorRange;   // metallicRoughnessのテクスチャを使う
		rootParameters[enRootParameter_MetallicRoughnessTexture].ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;              // ピクセルシェーダーで使う

		// サンプラーの設定を作る
		D3D12_STATIC_SAMPLER_DESC staticSamplerDesc{};
		staticSamplerDesc.Filter           = D3D12_FILTER_ANISOTROPIC;        // 斜めから見た面でも、ぼやけないように色を取る（異方性フィルタ）
		staticSamplerDesc.AddressU         = D3D12_TEXTURE_ADDRESS_MODE_WRAP; // U座標の繰り返し
		staticSamplerDesc.AddressV         = D3D12_TEXTURE_ADDRESS_MODE_WRAP; // V座標の繰り返し
		staticSamplerDesc.AddressW         = D3D12_TEXTURE_ADDRESS_MODE_WRAP; // W座標の繰り返し
		staticSamplerDesc.MipLODBias       = 0.0f;                            // ミップの段を計算どおりのまま使う（ずらさない）
		staticSamplerDesc.MaxAnisotropy    = 16;                              // 異方性で色を取る回数を、一番多い16回にする
		staticSamplerDesc.ComparisonFunc   = D3D12_COMPARISON_FUNC_NEVER;     // 比べないため使われないが、0は古いSDKで正しい値にならないため入れる
		staticSamplerDesc.MinLOD           = 0.0f;                            // 一番細かい段から使う
		staticSamplerDesc.MaxLOD           = D3D12_FLOAT32_MAX;               // ミップを全段使う
		staticSamplerDesc.ShaderRegister   = 0;                               // s0
		staticSamplerDesc.RegisterSpace    = 0;                               // レジスタの空間の番号
		staticSamplerDesc.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;   // ピクセルシェーダーで使う

		// ルートシグネチャの設定を作る
		D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
		rootSignatureDesc.Flags             = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
		rootSignatureDesc.NumParameters     = _countof(rootParameters);
		rootSignatureDesc.pParameters       = rootParameters;
		rootSignatureDesc.NumStaticSamplers = 1;
		rootSignatureDesc.pStaticSamplers   = &staticSamplerDesc;
		m_rootSignature.Initialize(device, rootSignatureDesc);

		// パイプラインステートを作る
		D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc{};
		pipelineStateDesc.pRootSignature                                   = m_rootSignature.GetRootSignature();
		pipelineStateDesc.VS                                               = m_vertexShader.GetByteCode();
		pipelineStateDesc.PS                                               = m_forwardPixelShader.GetByteCode();
		pipelineStateDesc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;           // RGBA全部書き込む
		pipelineStateDesc.SampleMask                                       = UINT_MAX;                               // 全てのピクセルを描く
		pipelineStateDesc.RasterizerState.FillMode                         = D3D12_FILL_MODE_SOLID;                  // 中を塗る
		pipelineStateDesc.RasterizerState.CullMode                         = D3D12_CULL_MODE_BACK;                   // 裏面は描かない
		pipelineStateDesc.RasterizerState.DepthClipEnable                  = TRUE;                                   // クリッピングする
		pipelineStateDesc.DepthStencilState.DepthEnable                    = TRUE;                                   // 深度で前後を比べる
		pipelineStateDesc.DepthStencilState.DepthWriteMask                 = D3D12_DEPTH_WRITE_MASK_ALL;             // 深度バッファに書き込む
		pipelineStateDesc.DepthStencilState.DepthFunc                      = D3D12_COMPARISON_FUNC_LESS;             // 今より手前なら描く
		pipelineStateDesc.InputLayout                                      = { INPUT_ELEMENT_DESCS, _countof(INPUT_ELEMENT_DESCS) };
		pipelineStateDesc.PrimitiveTopologyType                            = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE; // 三角形を描く
		pipelineStateDesc.NumRenderTargets                                 = 1;                                      // 描き先は1つ
		pipelineStateDesc.RTVFormats[0]                                    = RenderContext::RENDER_TARGET_FORMAT;    // 描き先と同じ形式
		pipelineStateDesc.DSVFormat                                        = RenderContext::DEPTH_STENCIL_FORMAT;    // 深度バッファと同じ形式
		pipelineStateDesc.SampleDesc.Count                                 = 1;                                      // マルチサンプリングしない
		CreateOpaquePipelineStates(device, pipelineStateDesc, m_forwardPipelineStates);

		// Gバッファに描くときは、ピクセルシェーダーと描き先だけを替える
		D3D12_GRAPHICS_PIPELINE_STATE_DESC gBufferPipelineStateDesc = pipelineStateDesc;
		gBufferPipelineStateDesc.PS               = m_gBufferPixelShader.GetByteCode();
		gBufferPipelineStateDesc.NumRenderTargets = enGBufferTarget_Num;
		for (UINT index = 0; index < enGBufferTarget_Num; ++index)
		{
			gBufferPipelineStateDesc.RTVFormats[index] = GBuffer::GetFormat(static_cast<EnGBufferTarget>(index));
		}
		CreateOpaquePipelineStates(device, gBufferPipelineStateDesc, m_gBufferPipelineStates);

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
		pipelineStateDesc.InputLayout = { SKINNED_INPUT_ELEMENT_DESCS, _countof(SKINNED_INPUT_ELEMENT_DESCS) };
		m_skinnedTransparentPipelineState.Initialize(device, pipelineStateDesc);
		pipelineStateDesc.VS          = m_vertexShader.GetByteCode();
		pipelineStateDesc.InputLayout = { INPUT_ELEMENT_DESCS, _countof(INPUT_ELEMENT_DESCS) };
		m_transparentPipelineState.Initialize(device, pipelineStateDesc);

		// 定数バッファを作る
		m_constantBuffer.Initialize(renderContext, core::enMemoryCategory_Render, RenderScene::MAX_RENDER_OBJECT_COUNT);
		m_boneMatricesConstantBuffer.Initialize(renderContext, core::enMemoryCategory_Render, RenderScene::MAX_BONE_MATRICES_COUNT);
	}


	void ModelPass::UpdateConstants(UINT frameIndex, const RenderScene& renderScene, const RenderView& renderView)
	{
		// 物ごとの行列（b0）と骨の行列（b3）を、枠の番号の場所に書き込む
		// GPUが読むのはコマンドリストを実行するときのため、物ごとに別の場所に書く。
		const core::Matrix& viewProjection = renderView.GetViewProjection();
		const auto&         renderObjects  = renderScene.GetRenderObjects();
		for (RenderObjectId renderObjectId = 0; renderObjectId < RenderScene::MAX_RENDER_OBJECT_COUNT; ++renderObjectId)
		{
			if (renderObjects.IsAllocated(renderObjectId) == false) continue;
			const RenderObject& renderObject = renderObjects[renderObjectId];

			ObjectConstants objectConstants{};
			objectConstants.worldViewProjection = renderObject.world * viewProjection;
			objectConstants.world               = renderObject.world;
			m_constantBuffer.Copy(frameIndex, objectConstants, renderObjectId);

			if (renderObject.boneMatricesId != RenderScene::INVALID_BONE_MATRICES_ID) {
				m_boneMatricesConstantBuffer.Copy(frameIndex, renderScene.GetBoneMatrices()[renderObject.boneMatricesId], renderObject.boneMatricesId);
			}
		}
	}


	void ModelPass::BeginRender(ID3D12GraphicsCommandList* commandList, ID3D12DescriptorHeap* shaderResourceViewDescriptorHeap, D3D12_GPU_VIRTUAL_ADDRESS lightConstantBufferAddress)
	{
		// ルートシグネチャをセットする。パイプラインステートはメッシュごとに替える
		commandList->SetGraphicsRootSignature(m_rootSignature.GetRootSignature());

		// テクスチャのSRVを探すヒープをセットする
		ID3D12DescriptorHeap* descriptorHeaps[] = { shaderResourceViewDescriptorHeap };
		commandList->SetDescriptorHeaps(1, descriptorHeaps);

		// ライトをセットする
		commandList->SetGraphicsRootConstantBufferView(enRootParameter_LightConstants, lightConstantBufferAddress);

		// インデックス3つにつき三角形1つを描くことを伝える
		commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	}


	void ModelPass::RenderDeferred(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene)
	{
		RenderOpaqueMeshes(commandList, frameIndex, renderScene, RenderPath::Deferred, m_gBufferPipelineStates);
	}


	void ModelPass::RenderForwardOpaque(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene)
	{
		RenderOpaqueMeshes(commandList, frameIndex, renderScene, RenderPath::ForwardOpaque, m_forwardPipelineStates);
	}


	void ModelPass::RenderForwardTransparent(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene, const RenderView& renderView)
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
			BindObject(commandList, frameIndex, meshDraw.renderObjectId, renderObject);

			const bool            skinned = renderObject.boneMatricesId != RenderScene::INVALID_BONE_MATRICES_ID;
			const resource::Mesh& mesh    = renderObject.model->GetMeshes()[meshDraw.meshIndex];
			DrawMesh(commandList, renderObject, mesh, skinned ? m_skinnedTransparentPipelineState.GetPipelineState() : m_transparentPipelineState.GetPipelineState());
		}
	}


	void ModelPass::CreateOpaquePipelineStates(ID3D12Device* device, D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc, OpaquePipelineStates& pipelineStates)
	{
		pipelineStateDesc.VS                       = m_vertexShader.GetByteCode();
		pipelineStateDesc.InputLayout              = { INPUT_ELEMENT_DESCS, _countof(INPUT_ELEMENT_DESCS) };
		pipelineStateDesc.RasterizerState.CullMode = D3D12_CULL_MODE_BACK;
		pipelineStates.standard.Initialize(device, pipelineStateDesc);

		// 毛は裏から見ると透けてしまうため、裏面も描く
		pipelineStateDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
		pipelineStates.doubleSided.Initialize(device, pipelineStateDesc);

		// 骨のあるモデルは、頂点シェーダーと頂点の読み方だけを替える
		pipelineStateDesc.VS          = m_skinnedVertexShader.GetByteCode();
		pipelineStateDesc.InputLayout = { SKINNED_INPUT_ELEMENT_DESCS, _countof(SKINNED_INPUT_ELEMENT_DESCS) };
		pipelineStates.skinnedDoubleSided.Initialize(device, pipelineStateDesc);
		pipelineStateDesc.RasterizerState.CullMode = D3D12_CULL_MODE_BACK;
		pipelineStates.skinned.Initialize(device, pipelineStateDesc);
	}


	void ModelPass::RenderOpaqueMeshes(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene, RenderPath renderPath, const OpaquePipelineStates& pipelineStates)
	{
		const auto& renderObjects = renderScene.GetRenderObjects();
		for (RenderObjectId renderObjectId = 0; renderObjectId < RenderScene::MAX_RENDER_OBJECT_COUNT; ++renderObjectId)
		{
			if (renderObjects.IsAllocated(renderObjectId) == false) continue;
			const RenderObject& renderObject = renderObjects[renderObjectId];
			BindObject(commandList, frameIndex, renderObjectId, renderObject);

			const bool skinned = renderObject.boneMatricesId != RenderScene::INVALID_BONE_MATRICES_ID;
			for (const resource::Mesh& mesh : renderObject.model->GetMeshes())
			{
				if (SelectRenderPath(renderObject.isVisible, mesh.alphaMode, renderObject.isForwardRendering) != renderPath) continue;

				// Maskのメッシュは裏面も描くため、パイプラインステートを切り替える
				const bool doubleSided = mesh.alphaMode == resource::AlphaMode::Mask;
				if (skinned) {
					DrawMesh(commandList, renderObject, mesh, doubleSided ? pipelineStates.skinnedDoubleSided.GetPipelineState() : pipelineStates.skinned.GetPipelineState());
				}
				else {
					DrawMesh(commandList, renderObject, mesh, doubleSided ? pipelineStates.doubleSided.GetPipelineState() : pipelineStates.standard.GetPipelineState());
				}
			}
		}
	}


	void ModelPass::BindObject(ID3D12GraphicsCommandList* commandList, UINT frameIndex, RenderObjectId renderObjectId, const RenderObject& renderObject)
	{
		commandList->SetGraphicsRootConstantBufferView(enRootParameter_ObjectConstants, m_constantBuffer.GetGpuVirtualAddress(frameIndex, renderObjectId));
		if (renderObject.boneMatricesId != RenderScene::INVALID_BONE_MATRICES_ID) {
			commandList->SetGraphicsRootConstantBufferView(enRootParameter_BoneMatrices, m_boneMatricesConstantBuffer.GetGpuVirtualAddress(frameIndex, renderObject.boneMatricesId));
		}
	}


	void ModelPass::DrawMesh(ID3D12GraphicsCommandList* commandList, const RenderObject& renderObject, const resource::Mesh& mesh, ID3D12PipelineState* pipelineState)
	{
		// パイプラインステートをセットする
		commandList->SetPipelineState(pipelineState);

		// 定数とテクスチャをセットする
		// b1にマテリアルの値を入れる
		MaterialConstants materialConstants{};
		materialConstants.baseColor = core::Vector4{ mesh.baseColorFactor[0], mesh.baseColorFactor[1], mesh.baseColorFactor[2], mesh.baseColorFactor[3] };
		materialConstants.metallic        = mesh.metallicFactor;
		materialConstants.roughness       = mesh.roughnessFactor;
		materialConstants.metallicOffset  = renderObject.metallicOffset;
		materialConstants.roughnessOffset = renderObject.roughnessOffset;
		commandList->SetGraphicsRoot32BitConstants(enRootParameter_MaterialConstants, sizeof(MaterialConstants) / sizeof(std::uint32_t), &materialConstants, 0);
		// t0にベースカラーのテクスチャのSRVを入れる
		commandList->SetGraphicsRootDescriptorTable(enRootParameter_BaseColorTexture, mesh.baseColorTexture->GetGpuHandle());
		// t1にアルファのテクスチャのSRVを入れる
		commandList->SetGraphicsRootDescriptorTable(enRootParameter_AlphaTexture, mesh.alphaTexture->GetGpuHandle());
		// t2に法線のテクスチャのSRVを入れる
		commandList->SetGraphicsRootDescriptorTable(enRootParameter_NormalTexture, mesh.normalTexture->GetGpuHandle());
		// t3にmetallicRoughnessのテクスチャのSRVを入れる
		commandList->SetGraphicsRootDescriptorTable(enRootParameter_MetallicRoughnessTexture, mesh.metallicRoughnessTexture->GetGpuHandle());

		// 描く
		// 頂点バッファをセットする。骨のあるモデルは、骨の番号と重みをスロット1に足す
		if (renderObject.boneMatricesId != RenderScene::INVALID_BONE_MATRICES_ID) {
			const D3D12_VERTEX_BUFFER_VIEW views[] = { mesh.vertexBuffer.GetView(), mesh.skinVertexBuffer.GetView() };
			commandList->IASetVertexBuffers(0, _countof(views), views);
		}
		else {
			commandList->IASetVertexBuffers(0, 1, &mesh.vertexBuffer.GetView());
		}
		// インデックスバッファをセットする
		commandList->IASetIndexBuffer(&mesh.indexBuffer.GetView());
		// メッシュを描く
		commandList->DrawIndexedInstanced(mesh.indexCount, 1, 0, 0, 0);
	}
} // namespace fangEngine::render
