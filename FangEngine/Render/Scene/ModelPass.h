/**
 * @file ModelPass.h
 * @brief モデルを描くパス
 */
#pragma once
#include <array>
#include <cstdint>
#include <d3d12.h>
#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"
#include "Render/Buffer/ConstantBuffer.h"
#include "Core/Math/Matrix.h"
#include "Core/Memory/MemoryCounter.h"
#include "Core/Noncopyable.h"
#include "Resource/Model/ModelData.h"
#include "Light/LightConstants.h"
#include "RenderPath.h"
#include "RenderScene.h"
#include "RenderView.h"
#include "Light/SceneLight.h"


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
			, m_pixelShader(memory, core::enMemoryCategory_Render) {}
		void Initialize(RenderContext& renderContext);

		/** @brief RenderSceneに登録されたモデルを全部描く */
		void Render(
			ID3D12GraphicsCommandList* commandList,
			ID3D12DescriptorHeap* shaderResourceViewDescriptorHeap,
			UINT frameIndex,
			const RenderScene& renderScene,
			const RenderView& renderView,
			const SceneLight& sceneLight
		);


	private:
		// 物ごとの行列をまとめた構造体(b0)
		struct ObjectConstants
		{
			core::Matrix worldViewProjection; // ワールド行列とビュー行列とプロジェクション行列の積
			core::Matrix world;               // ワールド行列
		};


	private:
		/** @brief 光と、物ごとの行列と骨の行列を定数バッファに書く */
		void UpdateConstants(UINT frameIndex, const RenderScene& renderScene, const RenderView& renderView, const SceneLight& sceneLight);
		/** @brief ルートシグネチャ、ヒープ、光をセットする */
		void BeginRender(ID3D12GraphicsCommandList* commandList, ID3D12DescriptorHeap* shaderResourceViewDescriptorHeap, UINT frameIndex);
		/** @brief 不透明のメッシュを描く */
		void RenderForwardOpaque(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene);
		/** @brief 半透明のメッシュを集め、奥から順に描く */
		void RenderForwardTransparent(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene, const RenderView& renderView);

		/** @brief 物の行列と骨の行列の場所をセットする */
		void BindObject(ID3D12GraphicsCommandList* commandList, UINT frameIndex, RenderObjectId renderObjectId, const RenderObject& renderObject);
		/** @brief メッシュ1つ分のマテリアルとテクスチャをセットして描く */
		void DrawMesh(ID3D12GraphicsCommandList* commandList, const RenderObject& renderObject, const resource::Mesh& mesh, ID3D12PipelineState* pipelineState);


	private:
		// 半透明のメッシュは全部の物を見てから並べるため、ここに集める
		static constexpr std::uint32_t MAX_TRANSPARENT_DRAW_COUNT = RenderScene::MAX_RENDER_OBJECT_COUNT * resource::MAX_MESH_COUNT;


		Shader                          m_vertexShader;                    // 頂点の位置を決めるシェーダー
		Shader                          m_skinnedVertexShader;             // 骨の行列で頂点を動かしてから位置を決めるシェーダー
		Shader                          m_pixelShader;                     // PBRの式で光を当て、アルファが0.5未満のピクセルを描かないシェーダー
		RootSignature                   m_rootSignature;                   // シェーダーに渡す値の場所を決めるルートシグネチャ
		PipelineState                   m_pipelineState;                   // シェーダーやルートシグネチャなどをまとめたパイプラインステート
		PipelineState                   m_doubleSidedPipelineState;        // MASKのメッシュ（毛など）を描くパイプラインステート
		PipelineState                   m_skinnedPipelineState;            // 骨のあるモデルを描くパイプラインステート
		PipelineState                   m_skinnedDoubleSidedPipelineState; // 骨のあるモデルのMASKのメッシュを描くパイプラインステート
		PipelineState                   m_transparentPipelineState;        // 後ろの色と混ぜ、深度を書かないパイプラインステート
		PipelineState                   m_skinnedTransparentPipelineState; // 骨のあるモデルの半透明のメッシュを描くパイプラインステート
		ConstantBuffer<ObjectConstants> m_constantBuffer;                  // 毎フレームの物ごとの行列をGPUへ渡す定数バッファ。RenderSceneの枠と同じ数だけ並べる
		ConstantBuffer<LightConstants>  m_lightConstantBuffer;             // 毎フレームの光の情報をGPUへ渡す定数バッファ
		ConstantBuffer<BoneMatrices>    m_boneMatricesConstantBuffer;      // 毎フレームの骨の行列をGPUへ渡す定数バッファ。RenderSceneの骨の枠と同じ数だけ並べる
		std::array<MeshDraw, MAX_TRANSPARENT_DRAW_COUNT> m_transparentDraws{};
	};
} // namespace fangEngine::render
