/**
 * @file GpuMemory.cpp
 * @brief GPUの物の大きさをGPUに聞く関数の実装
 */
#include "GpuMemory.h"

#include <cstdint>
#include <wrl/client.h>


namespace fangEngine::render
{
	size_t QueryGpuMemorySize(ID3D12Resource* resource)
	{
		if (resource == nullptr) return 0;

		Microsoft::WRL::ComPtr<ID3D12Device> device;
		resource->GetDevice(IID_PPV_ARGS(&device));

		const D3D12_RESOURCE_DESC resourceDesc = resource->GetDesc();
		const D3D12_RESOURCE_ALLOCATION_INFO allocationInfo = device->GetResourceAllocationInfo(0, 1, &resourceDesc);

		// 設定がおかしいとUINT64_MAXが返る
		if (allocationInfo.SizeInBytes == UINT64_MAX) return 0;

		return static_cast<size_t>(allocationInfo.SizeInBytes);
	}
} // namespace fangEngine::render
