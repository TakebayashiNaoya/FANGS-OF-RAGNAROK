/**
 * @file GBufferPass.h
 * @brief ディファードのメッシュの素材を、Gバッファに描くパス
 */
#pragma once
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"

#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"

#include "Render/Scene/ModelDrawer.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/**
	 * @brief ディファードのメッシュの素材を、Gバッファに描くパス
	 */
	class GBufferPass : private core::Noncopyable
	{
	public:
		explicit GBufferPass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Render)
			, m_skinnedVertexShader(memory, core::enMemoryCategory_Render)
			, m_pixelShader(memory, core::enMemoryCategory_Render)
		{}

		void Initialize(RenderContext& renderContext);

		/**
		 * @brief ディファードのメッシュの素材を、Gバッファに描く
		 * 受け取る物：描く物の一覧、行列とメッシュを描く処理（ModelDrawer）
		 * 描き先：Gバッファ3枚と深度バッファ
		 * 描き方：メッシュごとに、色や法線などの素材を3枚に分けて書く。ライトはまだ当てない
		 */
		void Render(RenderContext& renderContext, const RenderScene& renderScene, const ModelDrawer& modelDrawer);


	private:
		Shader                            m_vertexShader;        // 頂点の位置を決めるシェーダー
		Shader                            m_skinnedVertexShader; // 骨の行列で頂点を動かしてから位置を決めるシェーダー
		Shader                            m_pixelShader;         // 素材をGバッファに書き、アルファが0.5未満のピクセルを描かないシェーダー
		RootSignature                     m_rootSignature;
		ModelDrawer::OpaquePipelineStates m_pipelineStates;
	};
} // namespace fangEngine::render
