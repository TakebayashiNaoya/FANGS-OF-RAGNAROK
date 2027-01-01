/**
 * @file RenderTarget.cpp
 * @brief 画面の外に描く描き先を1枚持つクラスの実装
 */
#include "RenderTarget.h"

#include <algorithm>

#include "Core/Log.h"

#include "RenderContext.h"


namespace fangEngine::render
{
	void RenderTarget::Create(RenderContext& renderContext, const RenderTargetDesc& desc)
	{
		D3D12_RESOURCE_DESC resourceDesc{};
		resourceDesc.Dimension        = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		resourceDesc.Width            = desc.width;
		resourceDesc.Height           = desc.height;
		resourceDesc.DepthOrArraySize = 1;
		resourceDesc.MipLevels        = 1;
		resourceDesc.Format           = desc.format;
		resourceDesc.SampleDesc.Count = 1;
		resourceDesc.Flags            = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

		// 作るときに渡した色で消すと速いため、先に伝える。
		// 違う色で消すと警告が出る。
		D3D12_CLEAR_VALUE clearValue{};
		clearValue.Format = desc.format;
		std::copy(desc.clearColor.begin(), desc.clearColor.end(), clearValue.Color);

		HRESULT createResourceResult = renderContext.CreateResource(core::enMemoryCategory_Render, D3D12_HEAP_TYPE_DEFAULT, resourceDesc, desc.initialState, &clearValue, m_resource);
		core::FatalIfFailed(createResourceResult, L"レンダーターゲットの作成に失敗しました。");

		const DescriptorHeaps& descriptorHeaps = renderContext.GetDescriptorHeaps();
		m_rtvHandle = descriptorHeaps.GetRTVHandle(desc.rtvSlot);
		renderContext.GetDevice()->CreateRenderTargetView(m_resource.Get(), nullptr, m_rtvHandle);

		m_srvHandle = descriptorHeaps.GetSRVGpuHandle(desc.srvSlot);
		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
		srvDesc.Format                  = desc.format;
		srvDesc.ViewDimension           = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Texture2D.MipLevels     = 1;
		renderContext.GetDevice()->CreateShaderResourceView(m_resource.Get(), &srvDesc, descriptorHeaps.GetSRVCpuHandle(desc.srvSlot));

		m_state = desc.initialState;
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
