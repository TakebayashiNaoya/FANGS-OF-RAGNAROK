/**
 * @file UIPass.h
 * @brief UIのQuadをバックバッファへ描くパス
 */
#pragma once
#include <cstdint>
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"
#include "Core/Memory/StlAllocator.h"

#include "Render/RenderContext.h"
#include "Render/GpuResource.h"

#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"

#include "Render/UI/UIBatch.h"


namespace fangEngine::render
{
	// 前方宣言
	class UIDrawList;


	/**
	 * @brief UIDrawListのQuadを、並べた順にバックバッファへ描くパス
	 */
	class UIPass : private core::Noncopyable
	{
	public:
		static constexpr std::uint32_t	MAX_QUAD_COUNT	= 2048;	// 超えたらFatal


	public:
		explicit UIPass(core::Memory& memory);

		void Initialize(RenderContext& renderContext);

		/**
		 * @brief UIのQuadを、シーンの絵の上に描く
		 * 受け取る物：UIDrawList（このフレームに出すQuadを、描く順に並べた物）
		 * 描き先：outputTarget（今のバックバッファ）
		 * 描き方：同じ種類とテクスチャが続くQuadをまとめ、並べた順に描く
		 */
		void Render(RenderContext& renderContext, const UIDrawList& uiDrawList);


	private:
		const PipelineState& GetPipelineState(EnUIQuadType type) const;


	private:
		Shader			m_vertexShader;
		Shader			m_solidPixelShader;
		Shader			m_imagePixelShader;
		RootSignature	m_rootSignature;
		PipelineState	m_solidPipelineState;
		PipelineState	m_imagePipelineState;

		// GPUが前のフレームのQuadを読んでいる間に書き換えないよう、フレームの数だけ持つ
		GpuResource	m_vertexBuffers[RenderContext::RENDER_TARGET_COUNT];
		UIVertex*	m_mappedVertices[RenderContext::RENDER_TARGET_COUNT]{};

		core::Vector<UIBatch>	m_batches;	// 毎フレーム確保し直さないよう使い回す
	};
} // namespace fangEngine::render
