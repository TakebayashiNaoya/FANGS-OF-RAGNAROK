/**
 * @file RenderingEngine.h
 * @brief 描画のパスを全部持ち、1フレームを描く順に並べるクラス
 */
#pragma once
#include <Windows.h>
#include <d3d12.h>
#include "Core/Noncopyable.h"
#include "Render/Buffer/ConstantBuffer.h"
#include "Render/Debug/DebugLinePass.h"
#include "Render/Debug/DebugOverlay.h"
#include "Render/Debug/GBufferDebugPass.h"
#include "Render/UI/UIPass.h"
#include "DeferredLightingPass.h"
#include "GBuffer.h"
#include "Light/LightConstants.h"
#include "Light/SceneLight.h"
#include "ModelPass.h"
#include "RenderScene.h"
#include "RenderView.h"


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

		/** @brief Gバッファと、Gバッファを見せる絵を、バックバッファの大きさにそろえる */
		void SetGBufferSize(RenderContext& renderContext, UINT width, UINT height);

		/** @brief 1フレームを描く。BeginFrameとEndFrameの間で呼ぶ */
		void Execute(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView, const SceneLight& sceneLight, const UIDrawList& uiDrawList);

		/** @brief 物理が当たり判定の形を線で積む */
		DebugLinePass& GetDebugLinePass() { return m_debugLinePass; }
		DebugOverlay& GetDebugOverlay() { return m_debugOverlay; }


	private:
		/** @brief ディファードのメッシュの素材を、Gバッファに書く */
		void RenderToGBuffer(RenderContext& renderContext, const RenderScene& renderScene);
		/** @brief Gバッファと深度を読み、バックバッファにライトを当てた色を書く */
		void DeferredLighting(RenderContext& renderContext, const RenderView& renderView);
		/** @brief フォワードの不透明と半透明のメッシュを、バックバッファに描く */
		void ForwardRendering(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView);


	private:
		core::Memory& m_memory;

		ModelPass                      m_modelPass;
		GBuffer                        m_gBuffer;
		DeferredLightingPass           m_deferredLightingPass;
		ConstantBuffer<LightConstants> m_lightConstantBuffer; // フォワードとライティングが同じ値を読むため、ここで1回書く
		DebugLinePass                  m_debugLinePass;
		UIPass                         m_uiPass;
		GBufferDebugPass               m_gBufferDebugPass;
		DebugOverlay                   m_debugOverlay; // RenderContextのDeviceを使うため、先に壊れるように下に置く
	};
} // namespace fangEngine::render
