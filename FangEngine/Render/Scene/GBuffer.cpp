/**
 * @file GBuffer.cpp
 * @brief ディファードで素材を書き込む描き先をまとめたクラスの実装
 */
#include "GBuffer.h"

#include <iterator>

#include "Render/RenderContext.h"


namespace fangEngine::render
{
	namespace
	{
		// EnGBufferTargetの順に並べた形式。GBuffer.hlsliの書き方と合わせる
		constexpr DXGI_FORMAT FORMATS[] =
		{
			DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, // ベースカラー
			DXGI_FORMAT_R16G16B16A16_FLOAT,  // 法線
			DXGI_FORMAT_R8G8_UNORM,          // metallicとroughness
		};
		static_assert(std::size(FORMATS) == enGBufferTarget_Num);
	}


	void GBuffer::SetSize(RenderContext& renderContext, UINT width, UINT height)
	{
		if (width == m_width && height == m_height) return;

		// 前のフレームのコマンドが今の描き先を読んでいるかもしれないため、手放す前に待機。
		renderContext.WaitForGpu();

		// 渡された幅と高さで作る。
		for (UINT index = 0; index < enGBufferTarget_Num; ++index)
		{
			RenderTargetDesc desc{};
			desc.format = FORMATS[index];
			desc.width = width;
			desc.height = height;
			desc.initialState = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
			desc.rtvSlot = static_cast<EnRTVSlot>(enRTVSlot_GBuffer0 + index);
			desc.srvSlot = static_cast<EnSRVSlot>(enSRVSlot_GBuffer0 + index);

			m_gBufferTargets[index].Create(renderContext, desc);
			m_rtvHandles[index] = m_gBufferTargets[index].GetRTVHandle();
		}

		m_width  = width;
		m_height = height;
	}


	void GBuffer::Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after)
	{
		for (RenderTarget& renderTarget : m_gBufferTargets)
		{
			renderTarget.Transition(commandList, after);
		}
	}


	DXGI_FORMAT GBuffer::GetFormat(EnGBufferTarget target)
	{
		return FORMATS[target];
	}
} // namespace fangEngine::render
