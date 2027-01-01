/**
 * @file DeferredLightingPass.h
 * @brief Gバッファと深度を読み、画面全体にライトを当てるパス
 */
#pragma once
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"

#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;
	struct FrameData;
	struct FrameTargets;


	/**
	 * @brief Gバッファと深度を読み、画面全体にライトを当てるパス
	 */
	class DeferredLightingPass : private core::Noncopyable
	{
	public:
		explicit DeferredLightingPass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Render)
			, m_pixelShader(memory, core::enMemoryCategory_Render)
		{}

		void Initialize(RenderContext& renderContext);

		/** @brief 画面を覆う三角形を1つ描く */
		void Render(RenderContext& renderContext, FrameTargets& frameTargets, const FrameData& frameData);


	private:
		Shader			m_vertexShader;
		Shader			m_pixelShader;
		RootSignature	m_rootSignature;
		PipelineState	m_pipelineState;
	};
} // namespace fangEngine::render
