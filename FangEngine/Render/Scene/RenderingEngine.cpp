/**
 * @file RenderingEngine.cpp
 * @brief 描き先とパスを全部持ち、1フレームを描く順に並べるクラスの実装
 */
#include "RenderingEngine.h"

#include <array>
#include <cstdint>

#include "Render/RenderContext.h"

#include "FrameTargetFormats.h"
#include "Shadow/ShadowSettings.h"


namespace fangEngine::render
{
	namespace
	{
		// モデルのない所に見える色
		constexpr std::array<float, 4> SCENE_TARGET_CLEAR_COLOR = { 0.5f, 0.5f, 0.5f, 1.0f };


		/** @brief シーンのライトを、定数バッファ(b2)の形に詰める */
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


	void RenderingEngine::Initialize(HWND window, RenderContext& renderContext)
	{
		// シャドウマップはウィンドウの大きさで変わらないため、ここで1回だけ作る。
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
		m_shadowMapTarget.Create(renderContext, shadowMapDesc);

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
		m_debugOverlay.Initialize(window, renderContext);
	}


	void RenderingEngine::SetFrameTargetsSize(RenderContext& renderContext, UINT width, UINT height)
	{
		if (width == m_frameTargetsWidth && height == m_frameTargetsHeight) return;

		// 前のフレームのコマンドが今の描き先を使っているかもしれないため、手放す前に待つ。
		renderContext.WaitForGpu();

		renderContext.SetBackBufferSize(width, height);

		// 最初に使うGバッファのパスが書くため、書く状態で作る。
		DepthTargetDesc depthBufferDesc{};
		depthBufferDesc.format = DEPTH_BUFFER_TARGET_FORMAT;
		depthBufferDesc.width = width;
		depthBufferDesc.height = height;
		depthBufferDesc.sliceCount = 1;
		depthBufferDesc.srvDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		depthBufferDesc.initialState = D3D12_RESOURCE_STATE_DEPTH_WRITE;
		depthBufferDesc.firstDSVSlot = enDSVSlot_Depth;
		depthBufferDesc.srvSlot = enSRVSlot_Depth;
		m_depthBufferTarget.Create(renderContext, depthBufferDesc);

		m_gBufferTarget.Create(renderContext, width, height);

		// 最初に使うライティングのパスが書くため、書く状態で作る。
		RenderTargetDesc sceneDesc{};
		sceneDesc.format = SCENE_TARGET_FORMAT;
		sceneDesc.width = width;
		sceneDesc.height = height;
		sceneDesc.initialState = D3D12_RESOURCE_STATE_RENDER_TARGET;
		sceneDesc.clearColor = SCENE_TARGET_CLEAR_COLOR;
		sceneDesc.rtvSlot = enRTVSlot_Scene;
		sceneDesc.srvSlot = enSRVSlot_Scene;
		m_sceneTarget.Create(renderContext, sceneDesc);

		m_frameTargetsWidth = width;
		m_frameTargetsHeight = height;
	}


	void RenderingEngine::Execute(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView, const SceneLight& sceneLight, const UIDrawList& uiDrawList)
	{
		const UINT frameIndex = renderContext.GetBackBufferIndex();

		// 今のバックバッファを借りる
		m_outputTarget = renderContext.GetCurrentBackBufferTarget();

		// 定数バッファを書く
		// 影のパスも同じ行列を読むため、描く前に全部書く。
		m_lightConstantBuffer.Copy(frameIndex, CreateLightConstants(sceneLight, renderView));
		m_modelDrawer.UpdateConstants(frameIndex, renderScene, renderView);
		m_shadowMapPass.UpdateConstants(renderContext, renderView, sceneLight.directionLight);
		const D3D12_GPU_VIRTUAL_ADDRESS lightConstantBufferAddress = m_lightConstantBuffer.GetGpuVirtualAddress(frameIndex);

		// 影を落とす物を、太陽から見た深度としてシャドウマップに描く。
		renderContext.BeginGpuSection(enGpuSection_ShadowMap);
		SetShadowMapTarget(renderContext);
		m_shadowMapPass.Render(renderContext, m_shadowMapTarget, renderScene, m_modelDrawer);
		renderContext.EndGpuSection(enGpuSection_ShadowMap);

		// ディファードで描きたい物を、Gバッファと深度バッファに描く。
		SetGBufferTarget(renderContext);
		m_gBufferPass.Render(renderContext, renderScene, m_modelDrawer);

		// Gバッファと深度バッファとシャドウマップを読んで、sceneTargetにライティングの結果を書く。
		SetSceneTarget(renderContext);
		m_deferredLightingPass.Render(renderContext, m_gBufferTarget, m_depthBufferTarget, m_shadowMapTarget, renderView, lightConstantBufferAddress, m_shadowMapPass.GetConstantBufferAddress(renderContext));

		// 深度バッファも描き先に足し、sceneTargetにフォワードの物と当たり判定の線を重ねる。
		SetSceneTargetWithDepth(renderContext);
		m_forwardPass.Render(renderContext, renderScene, renderView, m_modelDrawer, lightConstantBufferAddress);
		m_debugLinePass.Render(renderContext, renderView);

		// outputTargetにシーンの絵を写し、UI、デバッグ情報の順に重ねる。
		SetOutputTarget(renderContext);
		m_outputPass.Render(renderContext, m_sceneTarget);
		m_uiPass.Render(renderContext, uiDrawList);
		m_debugOverlay.Render(renderContext);
	}




	//=====================================//
	// Executeの中だけで呼ぶ関数群
	//=====================================//
	void RenderingEngine::SetShadowMapTarget(RenderContext& renderContext)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();

		m_shadowMapTarget.Transition(commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

		// シャドウマップの大きさに描く
		const D3D12_VIEWPORT viewport{ 0.0f, 0.0f, static_cast<float>(SHADOW_MAP_SIZE), static_cast<float>(SHADOW_MAP_SIZE), 0.0f, 1.0f };
		const D3D12_RECT scissorRectangle{ 0, 0, static_cast<LONG>(SHADOW_MAP_SIZE), static_cast<LONG>(SHADOW_MAP_SIZE) };
		commandList->RSSetViewports(1, &viewport);
		commandList->RSSetScissorRects(1, &scissorRectangle);
	}


	void RenderingEngine::SetGBufferTarget(RenderContext& renderContext)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();

		m_gBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		m_depthBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

		const D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = m_depthBufferTarget.GetDSVHandle();
		commandList->OMSetRenderTargets(enGBufferSurface_Num, m_gBufferTarget.GetRTVHandles().data(), FALSE, &dsvHandle);
		renderContext.SetBackBufferViewport();

		commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	}


	void RenderingEngine::SetSceneTarget(RenderContext& renderContext)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();

		m_sceneTarget.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		m_gBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		m_depthBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		m_shadowMapTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

		const D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_sceneTarget.GetRTVHandle();
		commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);
		renderContext.SetBackBufferViewport();

		// モデルのない所はライティングが描かないため、先に消す
		commandList->ClearRenderTargetView(rtvHandle, SCENE_TARGET_CLEAR_COLOR.data(), 0, nullptr);
	}


	void RenderingEngine::SetSceneTargetWithDepth(RenderContext& renderContext)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();

		// ライティングが読んだ深度バッファを、フォワードで書けるようにする
		m_sceneTarget.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		m_depthBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE);

		const D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_sceneTarget.GetRTVHandle();
		const D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = m_depthBufferTarget.GetDSVHandle();
		commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, &dsvHandle);
		renderContext.SetBackBufferViewport();
	}


	void RenderingEngine::SetOutputTarget(RenderContext& renderContext)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();

		m_outputTarget->Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		m_sceneTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

		// OutputPassが画面の全部を上書きするため、先に消さない
		const D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_outputTarget->GetRTVHandle();
		commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);
		renderContext.SetBackBufferViewport();
	}
} // namespace fangEngine::render
