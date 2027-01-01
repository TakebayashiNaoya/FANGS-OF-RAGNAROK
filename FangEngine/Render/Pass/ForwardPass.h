/**
 * @file ForwardPass.h
 * @brief フォワードの不透明と半透明のメッシュを、sceneTargetに描くパス
 */
#pragma once
#include <array>
#include <cstdint>
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"

#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"

#include "Resource/Model/ModelData.h"
#include "Render/Scene/ModelDrawer.h"
#include "Render/Scene/RenderPath.h"
#include "Render/Scene/RenderScene.h"
#include "Render/Scene/RenderView.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/**
	 * @brief フォワードの不透明と半透明のメッシュを、sceneTargetに描くパス
	 */
	class ForwardPass : private core::Noncopyable
	{
	public:
		explicit ForwardPass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Render)
			, m_skinnedVertexShader(memory, core::enMemoryCategory_Render)
			, m_pixelShader(memory, core::enMemoryCategory_Render)
		{}

		void Initialize(RenderContext& renderContext);

		/**
		 * @brief フォワードのメッシュを、シーンの絵に重ねる
		 * 受け取る物：描く物の一覧、カメラ（半透明を並べる距離）、行列とメッシュを描く処理（ModelDrawer）、ライトの定数の番地
		 * 描き先：sceneTargetと深度バッファ
		 * 描き方：不透明を描いてから、半透明を奥から順に混ぜる。ライトはメッシュを描きながら計算する
		 */
		void Render(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView, const ModelDrawer& modelDrawer, D3D12_GPU_VIRTUAL_ADDRESS lightConstantBufferAddress);


	private:
		/** @brief 半透明のメッシュを集め、奥から順に描く */
		void RenderForwardTransparent(ID3D12GraphicsCommandList* commandList, UINT frameIndex, const RenderScene& renderScene, const RenderView& renderView, const ModelDrawer& modelDrawer);


	private:
		// 半透明のメッシュは全部の物を見てから並べるため、ここに集める
		static constexpr std::uint32_t MAX_TRANSPARENT_DRAW_COUNT = RenderScene::MAX_RENDER_OBJECT_COUNT * resource::MAX_MESH_COUNT;


		Shader                                           m_vertexShader;                    // 頂点の位置を決めるシェーダー
		Shader                                           m_skinnedVertexShader;             // 骨の行列で頂点を動かしてから位置を決めるシェーダー
		Shader                                           m_pixelShader;                     // PBRの式で光を当て、アルファが0.5未満のピクセルを描かないシェーダー
		RootSignature                                    m_rootSignature;
		ModelDrawer::OpaquePipelineStates                m_opaquePipelineStates;
		PipelineState                                    m_transparentPipelineState;        // 後ろの色と混ぜ、深度を書かないパイプラインステート
		PipelineState                                    m_skinnedTransparentPipelineState; // 骨のあるモデルの半透明のメッシュを描くパイプラインステート
		std::array<MeshDraw, MAX_TRANSPARENT_DRAW_COUNT> m_transparentDraws{};
	};
} // namespace fangEngine::render
