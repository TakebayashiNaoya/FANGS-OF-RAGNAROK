/**
 * @file RenderingEngine.cpp
 * @brief 描画のパスを全部持ち、1フレームを描く順に並べるクラスの実装
 */
#include "RenderingEngine.h"

#include <cstdint>

#include "Render/RenderContext.h"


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
		, m_modelPass(memory)
		, m_deferredLightingPass(memory)
		, m_debugLinePass(memory)
		, m_uiPass(memory)
	{
	}


	void RenderingEngine::Initialize(HWND window, RenderContext& renderContext)
	{
		m_shadowMapPass.Initialize(renderContext);
		m_modelPass.Initialize(renderContext);
		m_deferredLightingPass.Initialize(renderContext);
		m_lightConstantBuffer.Initialize(renderContext, core::enMemoryCategory_Render);
		m_uiPass.Initialize(renderContext);
		m_debugLinePass.Initialize(renderContext);

		// DebugOverlayは起動時のメモリの量を覚えるため、ほかを全部作ってから作る
		m_debugOverlay.Initialize(window, renderContext, m_memory);

		// 場所が変わらない物を置く
		// SRVは表の枠に書くため、描き先を作り直しても同じ場所にある。
		const DescriptorHeaps& descriptorHeaps = renderContext.GetDescriptorHeaps();
		m_frameData.shadowMapSRV = descriptorHeaps.GetSRVGpuHandle(enSRVSlot_ShadowMap);
		for (UINT index = 0; index < enGBufferSurface_Num; ++index)
		{
			m_frameData.gBufferSRVs[index] = descriptorHeaps.GetSRVGpuHandle(static_cast<EnSRVSlot>(enSRVSlot_GBuffer0 + index));
		}
		m_frameData.depthSRV = descriptorHeaps.GetSRVGpuHandle(enSRVSlot_Depth);
	}


	void RenderingEngine::SetFrameTargetsSize(RenderContext& renderContext, UINT width, UINT height)
	{
		if (width == m_frameTargetsWidth && height == m_frameTargetsHeight) return;

		// 前のフレームのコマンドが今の描き先を使っているかもしれないため、手放す前に待つ。
		renderContext.WaitForGpu();

		renderContext.SetBackBufferSize(width, height);
		m_frameTargets.gBufferTarget.Create(renderContext, width, height);

		m_frameTargetsWidth = width;
		m_frameTargetsHeight = height;
	}


	void RenderingEngine::Execute(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView, const SceneLight& sceneLight, const UIDrawList& uiDrawList)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT                 frameIndex  = renderContext.GetBackBufferIndex();

		// このフレームにパスが読む物を置く
		m_frameData.lightConstantBufferAddress = m_lightConstantBuffer.GetGpuVirtualAddress(frameIndex);
		m_frameData.renderScene = &renderScene;
		m_frameData.renderView = &renderView;
		m_frameData.sceneLight = &sceneLight;
		m_frameData.uiDrawList = &uiDrawList;

		// 定数バッファを書く
		m_lightConstantBuffer.Copy(frameIndex, CreateLightConstants(sceneLight, renderView));
		m_modelPass.UpdateConstants(frameIndex, renderScene, renderView);
		m_shadowMapPass.UpdateConstants(frameIndex, renderView, sceneLight.directionLight);

		// 影のパスはModelPassが書いた行列を読むため、定数を書いたあとに描く。
		RenderShadowMap(renderContext, renderScene);
		// RTVでGバッファに、DSVで深度バッファに描く。
		RenderToGBuffer(renderContext, renderScene);
		// バックバッファにGバッファと深度バッファを読んで、ライティングする。
		m_deferredLightingPass.Render(renderContext, m_frameData);
		// バックバッファにフォワードで描く。
		ForwardRendering(renderContext, renderScene, renderView);

		// 当たり判定の線、UI、デバッグ情報の順に上へ重ねる
		m_debugLinePass.Render(commandList, frameIndex, renderView);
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


	void RenderingEngine::RenderShadowMap(RenderContext& renderContext, const RenderScene& renderScene)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT frameIndex = renderContext.GetBackBufferIndex();

		m_shadowMapPass.Render(commandList, renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap(), frameIndex, renderScene, m_modelPass);

		// シャドウマップの大きさに替えたため、画面の大きさに戻す
		renderContext.SetBackBufferViewport();
	}


	void RenderingEngine::RenderToGBuffer(RenderContext& renderContext, const RenderScene& renderScene)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT                 frameIndex  = renderContext.GetBackBufferIndex();

		m_frameTargets.gBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET);
		const D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = renderContext.GetDepthBufferTarget().GetDSVHandle();
		commandList->OMSetRenderTargets(enGBufferSurface_Num, m_frameTargets.gBufferTarget.GetRTVHandles().data(), FALSE, &dsvHandle);

		m_modelPass.BeginRender(commandList, renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap(), m_lightConstantBuffer.GetGpuVirtualAddress(frameIndex));
		m_modelPass.RenderDeferred(commandList, frameIndex, renderScene);

		// 読むパスはSRVしか受け取らないため、読む状態に戻してから出る。
		m_frameTargets.gBufferTarget.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	}


	void RenderingEngine::ForwardRendering(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT                 frameIndex  = renderContext.GetBackBufferIndex();

		// 深度を書く状態に戻してから、DSVを付け直す
		renderContext.GetDepthBufferTarget().Transition(commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE);
		const D3D12_CPU_DESCRIPTOR_HANDLE backBufferRTVHandle = renderContext.GetBackBufferRTVHandle();
		const D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = renderContext.GetDepthBufferTarget().GetDSVHandle();
		commandList->OMSetRenderTargets(1, &backBufferRTVHandle, FALSE, &dsvHandle);

		// ライティングがルートシグネチャを替えたため、セットし直す
		m_modelPass.BeginRender(commandList, renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap(), m_lightConstantBuffer.GetGpuVirtualAddress(frameIndex));
		m_modelPass.RenderForwardOpaque(commandList, frameIndex, renderScene);
		m_modelPass.RenderForwardTransparent(commandList, frameIndex, renderScene, renderView);
	}
} // namespace fangEngine::render
