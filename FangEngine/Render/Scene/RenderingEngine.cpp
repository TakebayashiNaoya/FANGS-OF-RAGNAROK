/**
 * @file RenderingEngine.cpp
 * @brief 描画のパスを全部持ち、1フレームを描く順に並べるクラスの実装
 */
#include "RenderingEngine.h"

#include <cstdint>

#include "Render/RenderContext.h"

#include "Shadow/ShadowSettings.h"


namespace fangEngine::render
{
	namespace
	{
		/** @brief シーンの光を、定数バッファ(b2)の形に詰める */
		LightConstants CreateLightConstants(const SceneLight& sceneLight, const RenderView& renderView)
		{
			LightConstants lightConstants{};
			lightConstants.direction           = sceneLight.directionLight.direction;
			lightConstants.directionLightColor = sceneLight.directionLight.color;
			lightConstants.ambientLightColor   = sceneLight.ambientColor;
			lightConstants.cameraPosition      = renderView.GetCamera().position;
			lightConstants.pointLightCount     = static_cast<std::uint32_t>(sceneLight.pointLightCount);
			for (int pointLightIndex = 0; pointLightIndex < sceneLight.pointLightCount; ++pointLightIndex)
			{
				const PointLight& pointLight                         = sceneLight.pointLights[pointLightIndex];
				lightConstants.pointLights[pointLightIndex].position = pointLight.position;
				lightConstants.pointLights[pointLightIndex].range    = pointLight.range;
				lightConstants.pointLights[pointLightIndex].color    = pointLight.color;
			}
			return lightConstants;
		}
	}


	RenderingEngine::RenderingEngine(core::Memory& memory)
		: m_memory(memory)
		, m_shadowMapPass(memory)
		, m_gBufferPass(memory)
		, m_deferredLightingPass(memory)
		, m_forwardPass(memory)
		, m_debugLinePass(memory)
		, m_outputPass(memory)
		, m_uiPass(memory)
	{
	}


	void RenderingEngine::Initialize(HWND window, RenderContext& renderContext)
	{
		// シャドウマップは窓の大きさで変わらないため、ここで1回だけ作る。
		// 描く前に必ず切り替えるため、読む状態で作る。
		DepthTargetDesc shadowMapDesc{};
		shadowMapDesc.format = SHADOW_MAP_FORMAT;
		shadowMapDesc.width = SHADOW_MAP_SIZE;
		shadowMapDesc.height = SHADOW_MAP_SIZE;
		shadowMapDesc.sliceCount = SHADOW_CASCADE_COUNT;
		shadowMapDesc.srvDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
		shadowMapDesc.initialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
		shadowMapDesc.firstDSVSlot = enDSVSlot_ShadowMap0;
		shadowMapDesc.srvSlot = enSRVSlot_ShadowMap;
		m_frameTargets.shadowMapTarget.Create(renderContext, shadowMapDesc);

		m_shadowMapPass.Initialize(renderContext);
		m_gBufferPass.Initialize(renderContext);
		m_deferredLightingPass.Initialize(renderContext);
		m_forwardPass.Initialize(renderContext);
		m_lightConstantBuffer.Initialize(renderContext, core::enMemoryCategory_Render);
		m_modelDrawer.Initialize(renderContext);
		m_uiPass.Initialize(renderContext);
		m_debugLinePass.Initialize(renderContext);
		m_outputPass.Initialize(renderContext);

		// DebugOverlayは起動時のメモリの量を覚えるため、ほかを全部作ってから作る
		m_debugOverlay.Initialize(window, renderContext, m_memory);

		// 場所が変わらない物を置く
		m_frameData.modelDrawer = &m_modelDrawer;
	}


	void RenderingEngine::SetFrameTargetsSize(RenderContext& renderContext, UINT width, UINT height)
	{
		if (width == m_frameTargetsWidth && height == m_frameTargetsHeight) return;

		// 前のフレームのコマンドが今の描き先を使っているかもしれないため、手放す前に待つ。
		renderContext.WaitForGpu();

		renderContext.SetBackBufferSize(width, height);

		// 最初に使うGバッファの段が書くため、書く状態で作る。
		DepthTargetDesc depthBufferDesc{};
		depthBufferDesc.format = FrameTargets::DEPTH_BUFFER_TARGET_FORMAT;
		depthBufferDesc.width = width;
		depthBufferDesc.height = height;
		depthBufferDesc.sliceCount = 1;
		depthBufferDesc.srvDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		depthBufferDesc.initialState = D3D12_RESOURCE_STATE_DEPTH_WRITE;
		depthBufferDesc.firstDSVSlot = enDSVSlot_Depth;
		depthBufferDesc.srvSlot = enSRVSlot_Depth;
		m_frameTargets.depthBufferTarget.Create(renderContext, depthBufferDesc);

		m_frameTargets.gBufferTarget.Create(renderContext, width, height);

		// 最初に使うライティングのパスが書くため、書く状態で作る。
		RenderTargetDesc sceneDesc{};
		sceneDesc.format = FrameTargets::SCENE_TARGET_FORMAT;
		sceneDesc.width = width;
		sceneDesc.height = height;
		sceneDesc.initialState = D3D12_RESOURCE_STATE_RENDER_TARGET;
		sceneDesc.clearColor = FrameTargets::SCENE_TARGET_CLEAR_COLOR;
		sceneDesc.rtvSlot = enRTVSlot_Scene;
		sceneDesc.srvSlot = enSRVSlot_Scene;
		m_frameTargets.sceneTarget.Create(renderContext, sceneDesc);

		m_frameTargetsWidth = width;
		m_frameTargetsHeight = height;
	}


	void RenderingEngine::Execute(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView, const SceneLight& sceneLight, const UIDrawList& uiDrawList)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT                 frameIndex  = renderContext.GetBackBufferIndex();

		// このフレームの描き先と、パスが読む物を置く
		m_frameTargets.outputTarget = renderContext.GetCurrentBackBufferTarget();
		m_frameData.lightConstantBufferAddress = m_lightConstantBuffer.GetGpuVirtualAddress(frameIndex);
		m_frameData.renderScene = &renderScene;
		m_frameData.renderView = &renderView;
		m_frameData.sceneLight = &sceneLight;
		m_frameData.uiDrawList = &uiDrawList;

		// 定数バッファを書く
		// 影のパスも同じ行列を読むため、描く前に全部書く。
		m_lightConstantBuffer.Copy(frameIndex, CreateLightConstants(sceneLight, renderView));
		m_modelDrawer.UpdateConstants(frameIndex, renderScene, renderView);
		m_shadowMapPass.UpdateConstants(renderContext, m_frameData);

		// 影を落とす物を、シャドウマップに描く。
		m_shadowMapPass.Render(renderContext, m_frameTargets, m_frameData);
		// RTVでGバッファに、DSVで深度バッファに描く。
		m_gBufferPass.Render(renderContext, m_frameTargets, m_frameData);
		// Gバッファと深度バッファを読んで、sceneTargetにライティングの結果を書く。
		m_deferredLightingPass.Render(renderContext, m_frameTargets, m_frameData);
		// sceneTargetにフォワードで描く。
		m_forwardPass.Render(renderContext, m_frameTargets, m_frameData);

		// sceneTargetに当たり判定の線を重ねる。
		m_debugLinePass.Render(commandList, frameIndex, renderView);

		// outputTargetにシーンの絵を写し、UI、デバッグ情報の順に重ねる。
		m_outputPass.Render(renderContext, m_frameTargets, m_frameData);
		m_uiPass.Render(
			commandList,
			renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap(),
			frameIndex,
			uiDrawList,
			renderContext.GetBackBufferWidth(),
			renderContext.GetBackBufferHeight()
		);
		m_debugOverlay.Render(
			commandList,
			renderContext.GetCpuFrameMilliseconds(),
			renderContext.GetGpuFrameMilliseconds(),
			m_memory,
			renderContext
		);
	}
} // namespace fangEngine::render
