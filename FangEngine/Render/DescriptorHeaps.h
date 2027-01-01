/**
 * @file DescriptorHeaps.h
 * @brief RTV・DSV・SRVのディスクリプタヒープと、枠の番号の表を持つクラス
 */
#pragma once
#include <d3d12.h>
#include <wrl/client.h>

#include "Core/Noncopyable.h"


namespace fangEngine::render
{
	/** @brief RTVのヒープの番号 */
	enum EnRTVSlot
	{
		enRTVSlot_BackBuffer0,
		enRTVSlot_BackBuffer1,
		enRTVSlot_GBuffer0,
		enRTVSlot_GBuffer1,
		enRTVSlot_GBuffer2,
		enRTVSlot_Scene,
		enRTVSlot_Num,
	};


	/** @brief DSVのヒープの番号 */
	enum EnDSVSlot
	{
		enDSVSlot_Depth,
		enDSVSlot_ShadowMap0,
		enDSVSlot_ShadowMap1,
		enDSVSlot_ShadowMap2,
		enDSVSlot_ShadowMap3,
		enDSVSlot_Num,
	};


	/**
	 * @brief SRVのヒープの番号
	 * この後ろの番号は、テクスチャに読み込んだ順で配る。
	 */
	enum EnSRVSlot
	{
		enSRVSlot_Depth,
		enSRVSlot_GBuffer0,
		enSRVSlot_GBuffer1,
		enSRVSlot_GBuffer2,
		enSRVSlot_ShadowMap,
		enSRVSlot_Scene,
		enSRVSlot_Num,
	};


	/**
	 * @brief RTV・DSV・SRVのディスクリプタヒープを持つクラス
	 * 起動で数が決まる物は表の番号で引き、テクスチャのSRVだけを後ろから配る。
	 * ビューを書くのは、形式を知っているリソースの持ち主がする。
	 */
	class DescriptorHeaps : private core::Noncopyable
	{
	public:
		static constexpr UINT SRV_MAX_COUNT = 256; // SRVのヒープの数。これ以上はSRVを作れない。


	public:
		void Initialize(ID3D12Device* device);

		/** @brief テクスチャのSRVを1つ割り当てる */
		void AllocateSRV(D3D12_CPU_DESCRIPTOR_HANDLE* cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE* gpuHandle);

		inline D3D12_CPU_DESCRIPTOR_HANDLE GetRTVHandle(EnRTVSlot slot) const { return D3D12_CPU_DESCRIPTOR_HANDLE{ m_rtvHeapStart.ptr + slot * m_rtvIncrementSize }; }
		inline D3D12_CPU_DESCRIPTOR_HANDLE GetDSVHandle(EnDSVSlot slot) const { return D3D12_CPU_DESCRIPTOR_HANDLE{ m_dsvHeapStart.ptr + slot * m_dsvIncrementSize }; }
		inline D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCpuHandle(EnSRVSlot slot) const { return D3D12_CPU_DESCRIPTOR_HANDLE{ m_srvCpuHeapStart.ptr + slot * m_srvIncrementSize }; }
		inline D3D12_GPU_DESCRIPTOR_HANDLE GetSRVGpuHandle(EnSRVSlot slot) const { return D3D12_GPU_DESCRIPTOR_HANDLE{ m_srvGpuHeapStart.ptr + slot * m_srvIncrementSize }; }
		inline ID3D12DescriptorHeap* GetSRVDescriptorHeap() const { return m_srvDescriptorHeap.Get(); }
		/** @brief 表の番号も含めた、これまでに配ったSRVの数 */
		inline UINT GetSRVCount() const { return m_srvCount; }


	private:
		/** @brief ヒープを1つ作る */
		static Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE type, UINT count, D3D12_DESCRIPTOR_HEAP_FLAGS flags);


	private:
		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_rtvDescriptorHeap;
		D3D12_CPU_DESCRIPTOR_HANDLE                  m_rtvHeapStart{};
		UINT                                         m_rtvIncrementSize = 0;

		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_dsvDescriptorHeap;
		D3D12_CPU_DESCRIPTOR_HANDLE                  m_dsvHeapStart{};
		UINT                                         m_dsvIncrementSize = 0;

		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_srvDescriptorHeap;
		D3D12_CPU_DESCRIPTOR_HANDLE                  m_srvCpuHeapStart{};
		D3D12_GPU_DESCRIPTOR_HANDLE                  m_srvGpuHeapStart{};
		UINT                                         m_srvIncrementSize = 0;
		UINT                                         m_srvCount         = enSRVSlot_Num; // これまでに配ったSRVの数。表の番号の後ろから配る。
	};
} // namespace fangEngine::render
