/**
 * @file BackBufferTarget.h
 * @brief スワップチェーンのバックバッファを1枚持つクラス
 */
#pragma once
#include <d3d12.h>

#include "Core/Noncopyable.h"

#include "GpuResource.h"


namespace fangEngine::render
{
	/**
	 * @brief スワップチェーンのバックバッファを1枚持つクラス
	 * リソースはスワップチェーンが作るため、RenderTargetと違って受け取るだけにする。
	 */
	class BackBufferTarget : private core::Noncopyable
	{
	public:
		/** @brief スワップチェーンのリソースを受け取り、RTVを枠に書く */
		void Create(ID3D12Device* device, GpuResource&& resource, D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle);
		/** @brief リソースを手放す */
		void Release();

		/**
		 * @brief 次の状態へ切り替える
		 * 今と同じ状態なら、バリアを出さない。
		 */
		void Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after);

		/** @brief RTVのハンドルを返す */
		inline D3D12_CPU_DESCRIPTOR_HANDLE GetRTVHandle() const { return m_rtvHandle; }


	private:
		GpuResource                 m_resource;
		D3D12_CPU_DESCRIPTOR_HANDLE m_rtvHandle{};
		D3D12_RESOURCE_STATES       m_state = D3D12_RESOURCE_STATE_PRESENT; // 最後に積んだバリアの後の状態
	};
} // namespace fangEngine::render
