/**
 * @file ShadowMapPass.h
 * @brief 影を落とす物を太陽から見て、シャドウマップに描くパス
 */
#pragma once
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Core/Memory/MemoryCounter.h"
#include "Core/Math/Matrix.h"

#include "Render/RenderContext.h"
#include "Render/Pipeline/Shader.h"
#include "Render/Pipeline/RootSignature.h"
#include "Render/Pipeline/PipelineState.h"
#include "Render/Buffer/ConstantBuffer.h"

#include "Render/Scene/RenderScene.h"
#include "Render/Scene/RenderView.h"
#include "Render/Scene/Light/SceneLight.h"
#include "Render/Scene/Shadow/ShadowConstants.h"
#include "Render/Scene/Shadow/ShadowSettings.h"


namespace fangEngine::render
{
	// 前方宣言
	class DepthTarget;
	class ModelDrawer;


	// TODO：Crosslight Hullと比べて確かめる。
	/**
	 * @brief 影を落とす物を太陽から見て、シャドウマップに描くパス
	 * カスケードの分け方はこのパスの中に閉じ、ライティングには行列とシャドウマップだけを渡す。
	 */
	class ShadowMapPass : private core::Noncopyable
	{
	public:
		explicit ShadowMapPass(core::Memory& memory)
			: m_vertexShader(memory, core::enMemoryCategory_Render)
			, m_skinnedVertexShader(memory, core::enMemoryCategory_Render)
			, m_pixelShader(memory, core::enMemoryCategory_Render)
		{}

		void Initialize(RenderContext& renderContext);

		/**
		 * @brief カスケードごとのライトの行列を作り、影の定数を書く
		 * 受け取る物：カメラ（カスケードの分け方）、平行光の向き
		 */
		void UpdateConstants(const RenderContext& renderContext, const RenderView& renderView, const DirectionLight& directionLight);

		/**
		 * @brief 影を落とす物を、シャドウマップに描く
		 * 受け取る物：描く物の一覧、物の行列と骨の行列（ModelDrawerがこのフレームに書いた物）
		 * 描き先：シャドウマップ。カスケードごとのDSVは、ここでセットする
		 * 描き方：カスケードごとに、影を落とす物を全部、太陽から見た深度だけで描く
		 */
		void Render(RenderContext& renderContext, const DepthTarget& shadowMapTarget, const RenderScene& renderScene, const ModelDrawer& modelDrawer);

		inline ShadowSettings& GetSettings() { return m_settings; }
		inline D3D12_GPU_VIRTUAL_ADDRESS GetConstantBufferAddress(const RenderContext& renderContext) const { return m_constantBuffer.GetGpuVirtualAddress(renderContext.GetBackBufferIndex()); }


	private:
		// 影を描くパイプラインステートの組
		struct PipelineStates
		{
			PipelineState	standard;			// 骨のないモデル
			PipelineState	doubleSided;		// 骨のないモデルのMASKのメッシュ（毛など）
			PipelineState	skinned;			// 骨のあるモデル
			PipelineState	skinnedDoubleSided;	// 骨のあるモデルのMASKのメッシュ
		};


	private:
		Shader							m_vertexShader;										// 骨のないモデルを、ライトから見た位置へ写すシェーダー
		Shader							m_skinnedVertexShader;								// 骨の行列で頂点を動かしてから写すシェーダー
		Shader							m_pixelShader;										// MASKのメッシュの抜ける所を描かないシェーダー
		RootSignature					m_rootSignature;
		PipelineStates					m_pipelineStates;
		ConstantBuffer<ShadowConstants>	m_constantBuffer;									// ライティングへ渡す影の定数
		ShadowSettings					m_settings;											// 窓で替える設定
		core::Matrix					m_lightViewProjections[MAX_SHADOW_CASCADE_COUNT]{};	// カスケードごとに頂点シェーダーへ渡す行列
	};
} // namespace fangEngine::render
