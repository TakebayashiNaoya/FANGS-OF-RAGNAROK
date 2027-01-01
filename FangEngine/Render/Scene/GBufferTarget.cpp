/**
 * @file GBufferTarget.cpp
 * @brief ライティングに使う、モデルの表面の情報を書き込む描き先をまとめたクラスの実装
 */
#include "GBufferTarget.h"

#include <iterator>

#include "Render/RenderContext.h"


namespace fangEngine::render
{
	namespace
	{
		// EnGBufferSurfaceの順に並べた形式。GBuffer.hlsliの書き方と合わせる
		constexpr DXGI_FORMAT FORMATS[] =
		{
			DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, // ベースカラー
			DXGI_FORMAT_R16G16B16A16_FLOAT,  // 法線
			DXGI_FORMAT_R8G8_UNORM,          // metallicとroughness
		};
		static_assert(std::size(FORMATS) == enGBufferSurface_Num);
	}


	void GBufferTarget::Create(RenderContext& renderContext, UINT width, UINT height)
	{
		for (UINT index = 0; index < enGBufferSurface_Num; ++index)
		{
			RenderTargetDesc desc{};
			desc.format = FORMATS[index];
			desc.width = width;
			desc.height = height;
			desc.initialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
			desc.rtvSlot = static_cast<EnRTVSlot>(enRTVSlot_GBuffer0 + index);
			desc.srvSlot = static_cast<EnSRVSlot>(enSRVSlot_GBuffer0 + index);

			m_surfaceTargets[index].Create(renderContext, desc);
			m_rtvHandles[index] = m_surfaceTargets[index].GetRTVHandle();
		}
	}


	void GBufferTarget::Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after)
	{
		for (RenderTarget& surfaceTarget : m_surfaceTargets)
		{
			surfaceTarget.Transition(commandList, after);
		}
	}


	DXGI_FORMAT GBufferTarget::GetFormat(EnGBufferSurface surface)
	{
		return FORMATS[surface];
	}
} // namespace fangEngine::render
