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
	struct FrameData;
	struct FrameTargets;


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

		/** @brief ディファードのメッシュを、Gバッファと深度バッファに描く */
		void Render(RenderContext& renderContext, FrameTargets& frameTargets, const FrameData& frameData);


	private:
		Shader                            m_vertexShader;        // 頂点の位置を決めるシェーダー
		Shader                            m_skinnedVertexShader; // 骨の行列で頂点を動かしてから位置を決めるシェーダー
		Shader                            m_pixelShader;         // 素材をGバッファに書き、アルファが0.5未満のピクセルを描かないシェーダー
		RootSignature                     m_rootSignature;
		ModelDrawer::OpaquePipelineStates m_pipelineStates;
	};
} // namespace fangEngine::render
