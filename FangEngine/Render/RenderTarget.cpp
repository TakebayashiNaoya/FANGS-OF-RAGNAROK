/**
 * @file RenderTarget.cpp
 * @brief 画面の外に描く描き先を1枚持つクラスの実装
 */
#include "RenderTarget.h"

#include "Core/Log.h"

#include "RenderContext.h"


namespace fangEngine::render
{
	void RenderTarget::Initialize(core::EnMemoryCategory category, D3D12_CPU_DESCRIPTOR_HANDLE rtv, D3D12_CPU_DESCRIPTOR_HANDLE srvCpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE srvGpuHandle)
	{
		m_category = category;
		m_rtv = rtv;
		m_srvCpuHandle = srvCpuHandle;
		m_srvGpuHandle = srvGpuHandle;
	}


	void RenderTarget::Create(RenderContext& renderContext, DXGI_FORMAT format, UINT width, UINT height)
	{
		D3D12_RESOURCE_DESC resourceDesc{};
		resourceDesc.Dimension        = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		resourceDesc.Width            = width;
		resourceDesc.Height           = height;
		resourceDesc.DepthOrArraySize = 1;
		resourceDesc.MipLevels        = 1;
		resourceDesc.Format           = format;
		resourceDesc.SampleDesc.Count = 1;
		resourceDesc.Flags            = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

		// 描く前に必ず切り替えるため、読む状態で作る
		HRESULT createResourceResult = renderContext.CreateResource(m_category, D3D12_HEAP_TYPE_DEFAULT, resourceDesc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, m_resource);
		core::FatalIfFailed(createResourceResult, L"レンダーターゲットの作成に失敗しました。");

		renderContext.GetDevice()->CreateRenderTargetView(m_resource.Get(), nullptr, m_rtv);

		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
		srvDesc.Format                  = format;
		srvDesc.ViewDimension           = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Texture2D.MipLevels     = 1;
		renderContext.GetDevice()->CreateShaderResourceView(m_resource.Get(), &srvDesc, m_srvCpuHandle);

		m_state = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	}


	void RenderTarget::Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after)
	{
		if (after == m_state) return;

		D3D12_RESOURCE_BARRIER resourceBarrier{};
		resourceBarrier.Type                   = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		resourceBarrier.Transition.pResource   = m_resource.Get();
		resourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		resourceBarrier.Transition.StateBefore = m_state;
		resourceBarrier.Transition.StateAfter  = after;
		commandList->ResourceBarrier(1, &resourceBarrier);
		m_state = after;
	}
} // namespace fangEngine::render
