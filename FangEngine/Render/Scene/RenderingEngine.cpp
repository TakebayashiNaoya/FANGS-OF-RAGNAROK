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
		m_gBuffer.Initialize(renderContext);
		m_deferredLightingPass.Initialize(renderContext);
		m_lightConstantBuffer.Initialize(renderContext, core::enMemoryCategory_Render);
		m_uiPass.Initialize(renderContext);
		m_debugLinePass.Initialize(renderContext);

		// DebugOverlayは起動時のメモリの量を覚えるため、ほかを全部作ってから作る
		m_debugOverlay.Initialize(window, renderContext, m_memory);
	}


	void RenderingEngine::SetGBufferSize(RenderContext& renderContext, UINT width, UINT height)
	{
		m_gBuffer.SetSize(renderContext, width, height);
	}


	void RenderingEngine::Execute(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView, const SceneLight& sceneLight, const UIDrawList& uiDrawList)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT                 frameIndex  = renderContext.GetBackBufferIndex();

		// 定数バッファを書く
		m_lightConstantBuffer.Copy(frameIndex, CreateLightConstants(sceneLight, renderView));
		m_modelPass.UpdateConstants(frameIndex, renderScene, renderView);
		m_shadowMapPass.UpdateConstants(frameIndex, renderView, sceneLight.directionLight);

		// 影のパスはModelPassが書いた行列を読むため、定数を書いたあとに描く。
		RenderShadowMap(renderContext, renderScene);
		// RTVでGバッファに、DSVで深度バッファに描く。
		RenderToGBuffer(renderContext, renderScene);
		// バックバッファにGバッファと深度バッファを読んで、ライティングする。
		DeferredLighting(renderContext, renderView);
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

		m_gBuffer.Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
		const D3D12_CPU_DESCRIPTOR_HANDLE dsv = renderContext.GetDepthBuffer().GetDSV();
		commandList->OMSetRenderTargets(enGBufferTarget_Num, m_gBuffer.GetRTVs().data(), FALSE, &dsv);

		m_modelPass.BeginRender(commandList, renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap(), m_lightConstantBuffer.GetGpuVirtualAddress(frameIndex));
		m_modelPass.RenderDeferred(commandList, frameIndex, renderScene);
	}


	void RenderingEngine::DeferredLighting(RenderContext& renderContext, const RenderView& renderView)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT                 frameIndex  = renderContext.GetBackBufferIndex();

		// 深度を読む状態にする前に、DSVを外す
		const D3D12_CPU_DESCRIPTOR_HANDLE backBufferRTV = renderContext.GetBackBufferRTV();
		commandList->OMSetRenderTargets(1, &backBufferRTV, FALSE, nullptr);
		m_gBuffer.Transition(commandList, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		renderContext.GetDepthBuffer().Transition(commandList, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

		m_deferredLightingPass.Render(
			commandList,
			renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap(),
			m_gBuffer,
			renderContext.GetDepthBuffer().GetSRV(),
			renderView,
			m_lightConstantBuffer.GetGpuVirtualAddress(frameIndex)
		);
	}


	void RenderingEngine::ForwardRendering(RenderContext& renderContext, const RenderScene& renderScene, const RenderView& renderView)
	{
		ID3D12GraphicsCommandList* commandList = renderContext.GetCommandList();
		const UINT                 frameIndex  = renderContext.GetBackBufferIndex();

		// 深度を書く状態に戻してから、DSVを付け直す
		renderContext.GetDepthBuffer().Transition(commandList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE);
		const D3D12_CPU_DESCRIPTOR_HANDLE backBufferRTV = renderContext.GetBackBufferRTV();
		const D3D12_CPU_DESCRIPTOR_HANDLE dsv           = renderContext.GetDepthBuffer().GetDSV();
		commandList->OMSetRenderTargets(1, &backBufferRTV, FALSE, &dsv);

		// ライティングがルートシグネチャを替えたため、セットし直す
		m_modelPass.BeginRender(commandList, renderContext.GetDescriptorHeaps().GetSRVDescriptorHeap(), m_lightConstantBuffer.GetGpuVirtualAddress(frameIndex));
		m_modelPass.RenderForwardOpaque(commandList, frameIndex, renderScene);
		m_modelPass.RenderForwardTransparent(commandList, frameIndex, renderScene, renderView);
	}
} // namespace fangEngine::render
