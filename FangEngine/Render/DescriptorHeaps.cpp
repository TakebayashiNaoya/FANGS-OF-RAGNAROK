/**
 * @file DescriptorHeaps.cpp
 * @brief RTV・DSV・SRVのディスクリプタヒープと、枠の番号の表を持つクラスの実装
 */
#include "DescriptorHeaps.h"

#include "Core/Log.h"


namespace fangEngine::render
{
	void DescriptorHeaps::Initialize(ID3D12Device* device)
	{
		m_rtvDescriptorHeap = CreateDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, enRTVSlot_Num, D3D12_DESCRIPTOR_HEAP_FLAG_NONE);
		m_rtvHeapStart      = m_rtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
		m_rtvIncrementSize  = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

		m_dsvDescriptorHeap = CreateDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, enDSVSlot_Num, D3D12_DESCRIPTOR_HEAP_FLAG_NONE);
		m_dsvHeapStart      = m_dsvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
		m_dsvIncrementSize  = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);

		// シェーダーから読むため、SRVのヒープだけSHADER_VISIBLEにする
		m_srvDescriptorHeap = CreateDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, SRV_MAX_COUNT, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE);
		m_srvCpuHeapStart   = m_srvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
		m_srvGpuHeapStart   = m_srvDescriptorHeap->GetGPUDescriptorHandleForHeapStart();
		m_srvIncrementSize  = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	}


	void DescriptorHeaps::AllocateSRV(D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle)
	{
		if (m_srvCount == SRV_MAX_COUNT) {
			core::Fatal(L"SRV用のディスクリプタヒープの数が足りません。");
		}

		// 空いている番号を1つ取り出す
		EnSRVSlot slot = static_cast<EnSRVSlot>(m_srvCount);
		++m_srvCount;
		*cpuHandle = GetSRVCpuHandle(slot);
		*gpuHandle = GetSRVGpuHandle(slot);
	}


	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> DescriptorHeaps::CreateDescriptorHeap(ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE type, UINT count, D3D12_DESCRIPTOR_HEAP_FLAGS flags)
	{
		D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc{};
		descriptorHeapDesc.Type           = type;
		descriptorHeapDesc.NumDescriptors = count;
		descriptorHeapDesc.Flags          = flags;

		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap;
		HRESULT result = device->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(&descriptorHeap));
		core::FatalIfFailed(result, L"ディスクリプタヒープの作成に失敗しました。");
		return descriptorHeap;
	}
} // namespace fangEngine::render
