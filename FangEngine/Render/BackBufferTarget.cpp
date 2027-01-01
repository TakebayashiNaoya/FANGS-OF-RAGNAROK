/**
 * @file BackBufferTarget.cpp
 * @brief スワップチェーンのバックバッファを1枚持つクラスの実装
 */
#include "BackBufferTarget.h"

#include <utility>


namespace fangEngine::render
{
	void BackBufferTarget::Create(ID3D12Device* device, GpuResource&& resource, D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle)
	{
		m_resource = std::move(resource);
		m_rtvHandle = rtvHandle;
		device->CreateRenderTargetView(m_resource.Get(), nullptr, m_rtvHandle);

		// スワップチェーンのバッファは、画面に出す状態で始まる。
		m_state = D3D12_RESOURCE_STATE_PRESENT;
	}


	void BackBufferTarget::Release()
	{
		m_resource = GpuResource{};
	}


	void BackBufferTarget::Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after)
	{
		if (after == m_state) return;

		D3D12_RESOURCE_BARRIER resourceBarrier{};
		resourceBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		resourceBarrier.Transition.pResource = m_resource.Get();
		resourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		resourceBarrier.Transition.StateBefore = m_state;
		resourceBarrier.Transition.StateAfter = after;
		commandList->ResourceBarrier(1, &resourceBarrier);
		m_state = after;
	}
} // namespace fangEngine::render
