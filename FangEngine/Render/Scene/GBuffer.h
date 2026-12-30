/**
 * @file GBuffer.h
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


	/** @brief Gバッファの描き先の役割 */
	enum EnGBufferTarget
	{
		enGBufferTarget_BaseColor,         // rgb：ベースカラー
		enGBufferTarget_Normal,            // rgb：法線
		enGBufferTarget_MetallicRoughness, // r：metallic、g：roughness
		enGBufferTarget_Num,
	};


	/**
	 * @brief ディファードで素材を書き込む描き先をまとめたクラス
	 * 何をどの形式で書くかは、GBuffer.cppの表とGBuffer.hlsliで決める。
	 */
	class GBuffer : private core::Noncopyable
	{
	public:
		/** @brief RTVとSRVの枠を表から引いて、描き先に渡す */
		void Initialize(RenderContext& renderContext);

		/** @brief 大きさが今と違うときだけ、GPUを待って作り直す */
		void SetSize(RenderContext& renderContext, UINT width, UINT height);

		/** @brief 描き先の状態を全部切り替える */
		void Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after);

		const std::array<D3D12_CPU_DESCRIPTOR_HANDLE, enGBufferTarget_Num>& GetRTVs() const { return m_rtvs; }
		D3D12_GPU_DESCRIPTOR_HANDLE GetSRV(EnGBufferTarget target) const { return m_renderTargets[target].GetSRV(); }

		/** @brief パイプラインステートを作る側が、描き先の形式を読む */
		static DXGI_FORMAT GetFormat(EnGBufferTarget target);


	private:
		std::array<RenderTarget, enGBufferTarget_Num>                m_renderTargets;
		std::array<D3D12_CPU_DESCRIPTOR_HANDLE, enGBufferTarget_Num> m_rtvs{}; // OMSetRenderTargetsにまとめて渡すため、並べて持つ
		UINT                                                         m_width  = 0;
		UINT                                                         m_height = 0;
	};
} // namespace fangEngine::render
