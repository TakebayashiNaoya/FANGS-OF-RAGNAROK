/**
 * @file DepthTarget.h
 * @brief 深度を書き、あとのパスでシェーダーから読む描き先を持つクラス
 */
#pragma once
#include <cstdint>
#include <d3d12.h>
#include <dxgi.h>

#include "Core/Noncopyable.h"

#include "DescriptorHeaps.h"
#include "GpuResource.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/** @brief 深度の描き先の作り方 */
	struct DepthTargetDesc
	{
		DXGI_FORMAT				format			= DXGI_FORMAT_D32_FLOAT;			// DSVの形式。D32_FLOATかD16_UNORM
		UINT					width			= 0;
		UINT					height			= 0;
		std::uint32_t			sliceCount		= 1;								// DSVはスライスごとに1つ作る
		D3D12_SRV_DIMENSION		srvDimension	= D3D12_SRV_DIMENSION_TEXTURE2D;	// シェーダーがTexture2DとTexture2DArrayのどちらで読むか
		D3D12_RESOURCE_STATES	initialState	= D3D12_RESOURCE_STATE_DEPTH_WRITE;
		EnDSVSlot				firstDSVSlot	= enDSVSlot_Depth;					// 2枚目からは続く枠に書く
		EnSRVSlot				srvSlot			= enSRVSlot_Depth;
	};


	/**
	 * @brief 深度を書き、あとのパスでシェーダーから読む描き先を持つクラス
	 * カメラの深度バッファとシャドウマップの両方をこれで作る。
	 */
	class DepthTarget : private core::Noncopyable
	{
	public:
		static constexpr std::uint32_t	MAX_SLICE_COUNT	= 4;


	public:
		/**
		 * @brief リソースを作り、スライスごとのDSVと全体のSRVを枠に書く
		 * 前のリソースはここで手放すため、呼ぶ側が先にGPUを待つこと。
		 */
		void Create(RenderContext& renderContext, const DepthTargetDesc& desc);

		/**
		 * @brief 全部のスライスを次の状態へ切り替える
		 * 今と同じ状態なら、バリアを出さない。
		 */
		void Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after);

		/** @brief スライスごとのDSVを返す */
		inline D3D12_CPU_DESCRIPTOR_HANDLE GetDSVHandle(std::uint32_t sliceIndex = 0) const { return m_dsvHandles[sliceIndex]; }
		/** @brief 全部のスライスを読むSRVを返す */
		inline D3D12_GPU_DESCRIPTOR_HANDLE GetSRVHandle() const { return m_srvHandle; }


	private:
		GpuResource					m_resource;
		D3D12_CPU_DESCRIPTOR_HANDLE	m_dsvHandles[MAX_SLICE_COUNT]{};	// スライスごとのDSV
		D3D12_GPU_DESCRIPTOR_HANDLE	m_srvHandle{};
		D3D12_RESOURCE_STATES		m_state = D3D12_RESOURCE_STATE_COMMON;	// 最後に積んだバリアの後の状態
	};
} // namespace fangEngine::render
