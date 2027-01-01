/**
 * @file RenderingEngine.h
 * @brief 描画のパスを全部持ち、1フレームを描く順に並べるクラス
 */
#pragma once
#include <Windows.h>
#include <d3d12.h>

#include "Core/Noncopyable.h"
#include "Render/Buffer/ConstantBuffer.h"

#include "RenderScene.h"
#include "RenderView.h"
#include "Light/LightConstants.h"
#include "Light/SceneLight.h"

#include "FrameData.h"
#include "FrameTargets.h"
#include "ModelDrawer.h"
#include "Render/Pass/ShadowMapPass.h"
#include "Render/Pass/GBufferPass.h"
#include "Render/Pass/DeferredLightingPass.h"
#include "Render/Pass/ForwardPass.h"
#include "Render/Pass/DebugLinePass.h"
#include "Render/Pass/OutputPass.h"
#include "Render/Pass/UIPass.h"
#include "Render/Debug/DebugOverlay.h"


namespace fangEngine::render
{
	/**
	 * @brief 描画のパスを全部持ち、1フレームを描く順に並べるクラス
	 * 描く順とパスの持ち主を、ここを読めばわかるようにする。
	 */
	class RenderingEngine : private core::Noncopyable
	{
	public:
		explicit RenderingEngine(core::Memory& memory);
		void Initialize(HWND window, RenderContext& renderContext);

		/** @brief 大きさが変わっていたら、ウィンドウと同じ大きさの描き先を全部作り直す */
		void SetFrameTargetsSize(RenderContext& renderContext, UINT width, UINT height);

		/** @brief 1フレームを描く。BeginFrameとEndFrameの間で呼ぶ */
		void Execute(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView, const SceneLight& sceneLight, const UIDrawList& uiDrawList);

		/** @brief 物理が当たり判定の形を線で積む */
		DebugLinePass& GetDebugLinePass() { return m_debugLinePass; }
		DebugOverlay& GetDebugOverlay() { return m_debugOverlay; }


	private:
		//=====================================//
		// Executeの中だけで呼ぶ関数群
		// 描き先が替わる所で呼ぶ。パスは、上で呼んだ関数の描き先に描く。
		//=====================================//
		/** @brief シャドウマップを描き先にする。カスケードごとのDSVは、ShadowMapPassがセットする */
		void SetShadowMapTarget(RenderContext& renderContext);
		/** @brief Gバッファと深度バッファを描き先にし、深度を消す */
		void SetGBufferTarget(RenderContext& renderContext);
		/** @brief sceneTargetを描き先にして消し、Gバッファと深度バッファを読めるようにする */
		void SetSceneTarget(RenderContext& renderContext);
		/** @brief sceneTargetと深度バッファを描き先にする */
		void SetSceneTargetWithDepth(RenderContext& renderContext);
		/** @brief 今のバックバッファを描き先にし、sceneTargetを読めるようにする */
		void SetOutputTarget(RenderContext& renderContext);


	private:
		core::Memory& m_memory;
		FrameData     m_frameData;             // パスの間で受け渡す物
		FrameTargets  m_frameTargets;          // パスの描き先
		UINT          m_frameTargetsWidth  = 0;
		UINT          m_frameTargetsHeight = 0;

		ShadowMapPass                  m_shadowMapPass;
		GBufferPass                    m_gBufferPass;
		DeferredLightingPass           m_deferredLightingPass;
		ForwardPass                    m_forwardPass;
		ConstantBuffer<LightConstants> m_lightConstantBuffer; // フォワードとライティングが同じ値を読むため、ここで1回書く
		ModelDrawer                    m_modelDrawer;         // 影・Gバッファ・フォワードが同じ行列を読むため、ここで1回書く
		DebugLinePass                  m_debugLinePass;
		OutputPass                     m_outputPass;
		UIPass                         m_uiPass;
		DebugOverlay                   m_debugOverlay; // RenderContextのDeviceを使うため、先に壊れるように下に置く
	};
} // namespace fangEngine::render
