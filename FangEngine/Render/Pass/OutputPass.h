/**
 * @file OutputPass.h
 * @brief シーンの絵を、画面に出す描き先へ写すパス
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
	class RenderTarget;


	/**
	 * @brief シーンの絵を、画面に出す描き先へ写すパス
	 */
	class OutputPass : private core::Noncopyable
	{
	public:
		explicit OutputPass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Render)
			, m_pixelShader(memory, core::enMemoryCategory_Render)
		{}

		void Initialize(RenderContext& renderContext);

		/**
		 * @brief シーンの絵を、画面に出す描き先へ写す
		 * 受け取る物：sceneTarget（ライティングから線までを描き終えた絵）
		 * 描き先：outputTarget（今のバックバッファ）
		 * 描き方：画面を覆う三角形を1つ描き、ピクセルの色をそのまま写す
		 */
		void Render(RenderContext& renderContext, const RenderTarget& sceneTarget);


	private:
		Shader			m_vertexShader;
		Shader			m_pixelShader;
		RootSignature	m_rootSignature;
		PipelineState	m_pipelineState;
	};
} // namespace fangEngine::render
