/**
 * @file RenderTarget.h
 * @brief 画面の外に描く描き先を1枚持つクラス
 */
#pragma once
#include <d3d12.h>
#include <dxgi.h>

#include "Core/Memory/MemoryCounter.h"
#include "Core/Noncopyable.h"

#include "GpuResource.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/**
	 * @brief 画面の外に描く描き先を1枚持つクラス
	 * 描いた物を後の段でシェーダーから読むため、RTVとSRVを同じリソースに作る。
	 */
	class RenderTarget : private core::Noncopyable
	{
	public:
		/**
		 * @brief RTVとSRVの枠を覚える
		 * 読む側によってSRVのヒープが違うため、枠は呼ぶ側が渡す。
		 */
		void Initialize(core::EnMemoryCategory category, D3D12_CPU_DESCRIPTOR_HANDLE rtv, D3D12_CPU_DESCRIPTOR_HANDLE srvCpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE srvGpuHandle);

		/**
		 * @brief リソースを作り、RTVとSRVを同じ枠に書く
		 * 前のリソースはここで手放すため、呼ぶ側が先にGPUを待つこと。
		 */
		void Create(RenderContext& renderContext, DXGI_FORMAT format, UINT width, UINT height);

		/**
		 * @brief 次の状態へ切り替える
		 * 今と同じ状態なら、バリアを出さない。
		 */
		void Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after);

		inline D3D12_CPU_DESCRIPTOR_HANDLE GetRTV() const { return m_rtv; }
		inline D3D12_GPU_DESCRIPTOR_HANDLE GetSRV() const { return m_srvGpuHandle; }


	private:
		GpuResource                 m_resource;
		core::EnMemoryCategory      m_category = core::enMemoryCategory_Render;
		D3D12_CPU_DESCRIPTOR_HANDLE m_rtv{};
		D3D12_CPU_DESCRIPTOR_HANDLE m_srvCpuHandle{};
		D3D12_GPU_DESCRIPTOR_HANDLE m_srvGpuHandle{};
		D3D12_RESOURCE_STATES       m_state = D3D12_RESOURCE_STATE_COMMON; // 最後に積んだバリアの後の状態
	};
} // namespace fangEngine::render
