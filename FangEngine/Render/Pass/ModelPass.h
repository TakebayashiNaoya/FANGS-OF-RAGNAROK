/**
 * @file ModelPass.h
 * @brief モデルを描くパス
 */
#pragma once
#include <array>
#include <cstdint>
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"
#include "Core/Math/Matrix.h"

#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"
#include "Render/Buffer/ConstantBuffer.h"

#include "Resource/Model/ModelData.h"
#include "Render/Scene/RenderPath.h"
#include "Render/Scene/RenderScene.h"
#include "Render/Scene/RenderView.h"


namespace fangEngine::resource
{
	struct Mesh;
}


namespace fangEngine::render
{
	/**
	 * @brief モデルを描くパス
	 */
	class ModelPass : private core::Noncopyable
	{
	public:
		explicit ModelPass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Render)
			, m_skinnedVertexShader(memory, core::enMemoryCategory_Render)
			, m_forwardPixelShader(memory, core::enMemoryCategory_Render)
			, m_gBufferPixelShader(memory, core::enMemoryCategory_Render)
		{}

		void Initialize(RenderContext& renderContext);

		/** @brief 物ごとの行列と骨の行列を定数バッファに書く */
		void UpdateConstants(UINT frameIndex, const RenderScene& renderScene, const RenderView& renderView);
		/**
		 * @brief ルートシグネチャ、ヒープ、ライトをセットする
		 * 間のライティングがルートシグネチャを替えるため、Gバッファの前とフォワードの前で呼ぶ。
		 */
		void BeginRender(ID3D12GraphicsCommandList* commandList, ID3D12DescriptorHeap* srvDescriptorHeap, D3D12_GPU_VIRTUAL_ADDRESS lightConstantBufferAddress);
		/** @brief ディファードのメッシュを、Gバッファに描く */
		void RenderDeferred(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene);
		/** @brief フォワードの不透明のメッシュを描く */
		void RenderForwardOpaque(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene);
		/** @brief 半透明のメッシュを集め、奥から順に描く */
		void RenderForwardTransparent(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene, const RenderView& renderView);

		// 影のパスが同じ行列を読むため、場所を渡す
		inline D3D12_GPU_VIRTUAL_ADDRESS GetObjectConstantBufferAddress(UINT frameIndex, RenderObjectId renderObjectId) const { return m_constantBuffer.GetGpuVirtualAddress(frameIndex, renderObjectId); }
		inline D3D12_GPU_VIRTUAL_ADDRESS GetBoneMatricesConstantBufferAddress(UINT frameIndex, BoneMatricesId boneMatricesId) const { return m_boneMatricesConstantBuffer.GetGpuVirtualAddress(frameIndex, boneMatricesId); }


	private:
		// 物ごとの行列をまとめた構造体(b0)
		struct ObjectConstants
		{
			core::Matrix	worldViewProjection;	// ワールド行列とビュー行列とプロジェクション行列の積
			core::Matrix	world;					// ワールド行列
		};

		// 不透明のメッシュを描くパイプラインステートの組
		struct OpaquePipelineStates
		{
			PipelineState	standard;			// 骨のないモデル
			PipelineState	doubleSided;		// 骨のないモデルのMASKのメッシュ（毛など）
			PipelineState	skinned;			// 骨のあるモデル
			PipelineState	skinnedDoubleSided;	// 骨のあるモデルのMASKのメッシュ
		};


	private:
		/** @brief 頂点シェーダーと裏面の描き方を替えて、不透明の組を作る */
		void CreateOpaquePipelineStates(ID3D12Device* device, D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc, OpaquePipelineStates& pipelineStates);
		/** @brief パスが合うメッシュだけを、組から選んだパイプラインステートで描く */
		void RenderOpaqueMeshes(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene, RenderPath renderPath, const OpaquePipelineStates& pipelineStates);

		/** @brief 物の行列と骨の行列の場所をセットする */
		void BindObject(ID3D12GraphicsCommandList* commandList, UINT frameIndex, RenderObjectId renderObjectId, const RenderObject& renderObject);
		/** @brief メッシュ1つ分のマテリアルとテクスチャをセットして描く */
		void DrawMesh(ID3D12GraphicsCommandList* commandList, const RenderObject& renderObject, const resource::Mesh& mesh, ID3D12PipelineState* pipelineState);


	private:
		// 半透明のメッシュは全部の物を見てから並べるため、ここに集める
		static constexpr std::uint32_t	MAX_TRANSPARENT_DRAW_COUNT	= RenderScene::MAX_RENDER_OBJECT_COUNT * resource::MAX_MESH_COUNT;


		Shader							m_vertexShader;						// 頂点の位置を決めるシェーダー
		Shader							m_skinnedVertexShader;				// 骨の行列で頂点を動かしてから位置を決めるシェーダー
		Shader							m_forwardPixelShader;				// PBRの式で光を当て、アルファが0.5未満のピクセルを描かないシェーダー
		Shader							m_gBufferPixelShader;				// 素材をGバッファに書き、アルファが0.5未満のピクセルを描かないシェーダー
		RootSignature					m_rootSignature;					// シェーダーに渡す値の場所を決めるルートシグネチャ
		OpaquePipelineStates			m_forwardPipelineStates;			// 不透明をフォワードで描くパイプラインステートの組
		OpaquePipelineStates			m_gBufferPipelineStates;			// 不透明をGバッファに描くパイプラインステートの組
		PipelineState					m_transparentPipelineState;			// 後ろの色と混ぜ、深度を書かないパイプラインステート
		PipelineState					m_skinnedTransparentPipelineState;	// 骨のあるモデルの半透明のメッシュを描くパイプラインステート
		ConstantBuffer<ObjectConstants>	m_constantBuffer;					// 毎フレームの物ごとの行列をGPUへ渡す定数バッファ。RenderSceneの枠と同じ数だけ並べる
		ConstantBuffer<BoneMatrices>	m_boneMatricesConstantBuffer;		// 毎フレームの骨の行列をGPUへ渡す定数バッファ。RenderSceneの骨の枠と同じ数だけ並べる
		std::array<MeshDraw, MAX_TRANSPARENT_DRAW_COUNT>	m_transparentDraws{};
	};
} // namespace fangEngine::render
