/**
 * @file ModelPass.h
 * @brief モデルを描くパス
 */
#pragma once
#include <d3d12.h>
#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"
#include "Render/Buffer/ConstantBuffer.h"
#include "Core/Math/Matrix.h"
#include "Core/Memory/MemoryCounter.h"
#include "LightConstants.h"
#include "RenderScene.h"
#include "RenderView.h"
#include "SceneLight.h"


namespace fangEngine::render
{
	/**
	 * @brief モデルを描くパス
	 */
	class ModelPass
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
		Shader                          m_vertexShader;                    // 頂点の位置を決めるシェーダー
		Shader                          m_skinnedVertexShader;             // 骨の行列で頂点を動かしてから位置を決めるシェーダー
		Shader                          m_pixelShader;                     // PBRの式で光を当て、アルファが0.5未満のピクセルを描かないシェーダー
		RootSignature                   m_rootSignature;                   // シェーダーに渡す値の場所を決めるルートシグネチャ
		PipelineState                   m_pipelineState;                   // シェーダーやルートシグネチャなどをまとめたパイプラインステート
		PipelineState                   m_doubleSidedPipelineState;        // MASKのメッシュ（毛など）を描くパイプラインステート
		PipelineState                   m_skinnedPipelineState;            // 骨のあるモデルを描くパイプラインステート
		PipelineState                   m_skinnedDoubleSidedPipelineState; // 骨のあるモデルのMASKのメッシュを描くパイプラインステート
		ConstantBuffer<ObjectConstants> m_constantBuffer;                  // 毎フレームの物ごとの行列をGPUへ渡す定数バッファ。RenderSceneの枠と同じ数だけ並べる
		ConstantBuffer<LightConstants>  m_lightConstantBuffer;             // 毎フレームの光の情報をGPUへ渡す定数バッファ
		ConstantBuffer<BoneMatrices>    m_boneMatricesConstantBuffer;      // 毎フレームの骨の行列をGPUへ渡す定数バッファ。RenderSceneの骨の枠と同じ数だけ並べる
	};
} // namespace fangEngine::render
