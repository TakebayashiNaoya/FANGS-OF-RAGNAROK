/**
 * @file GBufferTarget.h
 * @brief ディファードで素材を書き込む描き先をまとめたクラス
 */
#pragma once
#include <array>
#include <d3d12.h>
#include <dxgi.h>

#include "Core/Noncopyable.h"

#include "Render/RenderTarget.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/** @brief Gバッファの3枚が、それぞれ何を書く描き先か */
	enum EnGBufferSurface
	{
		enGBufferSurface_BaseColor,         // rgb：ベースカラー
		enGBufferSurface_Normal,            // xyz：法線
		enGBufferSurface_MetallicRoughness, // r：metallic、g：roughness
		enGBufferSurface_Num,
	};


	/**
	 * @brief ディファードで素材を書き込む描き先をまとめたクラス
	 * 何をどの形式で書くかは、GBufferTarget.cppの表とGBuffer.hlsliで決める。
	 */
	class GBufferTarget : private core::Noncopyable
	{
	public:
		/**
		 * @brief 3枚を引数の大きさで作る
		 * 前のリソースはここで手放すため、呼ぶ側が先にGPUを待つこと。
		 */
		void Create(RenderContext& renderContext, UINT width, UINT height);

		/** @brief 3枚を同じ次の状態へ切り替える */
		void Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after);

		/** @brief RTVの配列を返す */
		const std::array<D3D12_CPU_DESCRIPTOR_HANDLE, enGBufferSurface_Num>& GetRTVHandles() const { return m_rtvHandles; }
		/** @brief 1枚のSRVを返す */
		D3D12_GPU_DESCRIPTOR_HANDLE GetSRVHandle(EnGBufferSurface surface) const { return m_surfaceTargets[surface].GetSRVHandle(); }

		/** @brief パイプラインステートを作る側が、描き先の形式を読む */
		static DXGI_FORMAT GetFormat(EnGBufferSurface surface);


	private:
		std::array<RenderTarget, enGBufferSurface_Num>                m_surfaceTargets;
		std::array<D3D12_CPU_DESCRIPTOR_HANDLE, enGBufferSurface_Num> m_rtvHandles{}; // OMSetRenderTargetsにまとめて渡すため、並べて持つ
	};
} // namespace fangEngine::render
