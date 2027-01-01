/**
 * @file RenderTarget.h
 * @brief 画面の外に描く描き先を1枚持つクラス
 */
#pragma once
#include <array>
#include <d3d12.h>
#include <dxgi.h>

#include "Core/Noncopyable.h"

#include "DescriptorHeaps.h"
#include "GpuResource.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/** @brief 描き先の作り方 */
	struct RenderTargetDesc
	{
		DXGI_FORMAT           format       = DXGI_FORMAT_R8G8B8A8_UNORM;
		UINT                  width        = 0;
		UINT                  height       = 0;
		D3D12_RESOURCE_STATES initialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
		std::array<float, 4>  clearColor{}; // 消すときに塗る色
		EnRTVSlot             rtvSlot      = enRTVSlot_GBuffer0;
		EnSRVSlot             srvSlot      = enSRVSlot_GBuffer0;
	};


	/**
	 * @brief 画面の外に描く描き先を1枚持つクラス
	 * 描いた物を後の段でシェーダーから読むため、RTVとSRVを同じリソースに作る。
	 */
	class RenderTarget : private core::Noncopyable
	{
	public:
		/**
		 * @brief リソースを作り、RTVとSRVを枠に書く
		 * 前のリソースはここで手放すため、呼ぶ側が先にGPUを待つこと。
		 */
		void Create(RenderContext& renderContext, const RenderTargetDesc& desc);

		/**
		 * @brief 次の状態へ切り替える
		 * 今と同じ状態なら、バリアを出さない。
		 */
		void Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after);

		/** @brief RTVを返す */
		inline D3D12_CPU_DESCRIPTOR_HANDLE GetRTVHandle() const { return m_rtvHandle; }
		/** @brief SRVを返す */
		inline D3D12_GPU_DESCRIPTOR_HANDLE GetSRVHandle() const { return m_srvHandle; }


	private:
		GpuResource                 m_resource;
		D3D12_CPU_DESCRIPTOR_HANDLE m_rtvHandle{};
		D3D12_GPU_DESCRIPTOR_HANDLE m_srvHandle{};
		D3D12_RESOURCE_STATES       m_state = D3D12_RESOURCE_STATE_COMMON; // 最後に積んだバリアの後の状態
	};
} // namespace fangEngine::render
