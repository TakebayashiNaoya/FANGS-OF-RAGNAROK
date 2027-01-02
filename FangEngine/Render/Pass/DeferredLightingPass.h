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
	class DepthTarget;
	class GBufferTarget;
	class RenderContext;
	class RenderView;


	/**
	 * @brief Gバッファと深度を読み、画面全体にライトを当てるパス
	 */
	class DeferredLightingPass : private core::Noncopyable
	{
	public:
		DeferredLightingPass()
			: m_vertexShader(core::enMemoryCategory_Render)
			, m_pixelShader(core::enMemoryCategory_Render)
		{}

		void Initialize(RenderContext& renderContext);

		/**
		 * @brief Gバッファの表面の情報にライトを当て、シーンの絵を作る
		 * 受け取る物：Gバッファ（モデルの表面の情報）、深度バッファとカメラ（ピクセルの位置を戻す）、シャドウマップ、ライトと影の定数の番地
		 * 描き先：sceneTarget
		 * 描き方：画面を覆う三角形を1つ描き、ピクセルごとにライトを計算する
		 */
		void Render(RenderContext& renderContext, const GBufferTarget& gBufferTarget, const DepthTarget& depthBufferTarget, const DepthTarget& shadowMapTarget, const RenderView& renderView, D3D12_GPU_VIRTUAL_ADDRESS lightConstantBufferAddress, D3D12_GPU_VIRTUAL_ADDRESS shadowConstantBufferAddress);


	private:
		Shader			m_vertexShader;
		Shader			m_pixelShader;
		RootSignature	m_rootSignature;
		PipelineState	m_pipelineState;
	};
} // namespace fangEngine::render
