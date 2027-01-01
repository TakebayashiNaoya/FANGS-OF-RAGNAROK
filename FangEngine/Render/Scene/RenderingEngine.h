/**
 * @file RenderingEngine.h
 * @brief 描き先とパスを全部持ち、1フレームを描く順に並べるクラス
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

#include "Render/BackBufferTarget.h"
#include "Render/DepthTarget.h"
#include "Render/RenderTarget.h"
#include "GBufferTarget.h"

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
	// 前方宣言
	class UIDrawList;


	/**
	 * @brief 描き先とパスを全部持ち、1フレームを描く順に並べるクラス
	 * どのパスがどの描き先に、どの順で描くかを、ここを読めばわかるようにする。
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

		// 描き先
		DepthTarget			m_shadowMapTarget;			// 太陽から見た深度
		DepthTarget			m_depthBufferTarget;		// カメラから見た深度
		GBufferTarget		m_gBufferTarget;			// ライティングに使う、モデルの表面の色・法線・metallic・roughness
		RenderTarget		m_sceneTarget;				// ライティングの結果を入れ、フォワードと当たり判定の線を重ねて描画する
		BackBufferTarget*	m_outputTarget	= nullptr;	// 今のバックバッファを、Executeの頭で取得

		// ウィンドウの大きさが変わったかを確かめるため、作ったときの大きさを覚える
		UINT	m_frameTargetsWidth		= 0;
		UINT	m_frameTargetsHeight	= 0;

		// 複数のパスが読む物。Executeの頭で、フレームごとに1回だけ書く。
		ConstantBuffer<LightConstants>	m_lightConstantBuffer;	// シーンのライト。ライティングとフォワードが読む
		ModelDrawer						m_modelDrawer;			// 物と骨の行列。影・Gバッファ・フォワードが読む

		// パス
		ShadowMapPass			m_shadowMapPass;
		GBufferPass				m_gBufferPass;
		DeferredLightingPass	m_deferredLightingPass;
		ForwardPass				m_forwardPass;
		DebugLinePass			m_debugLinePass;
		OutputPass				m_outputPass;
		UIPass					m_uiPass;
		DebugOverlay			m_debugOverlay;
	};
} // namespace fangEngine::render
