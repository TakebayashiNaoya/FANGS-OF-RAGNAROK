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
			DXGI_FORMAT_R10G10B10A2_UNORM,   // 法線
			DXGI_FORMAT_R8G8_UNORM,          // metallicとroughness
		};
		static_assert(std::size(FORMATS) == enGBufferTarget_Num);
	}


	void GBuffer::Initialize(RenderContext& renderContext)
	{
		DescriptorHeaps& descriptorHeaps = renderContext.GetDescriptorHeaps();
		for (UINT index = 0; index < enGBufferTarget_Num; ++index)
		{
			const EnRTVSlot rtvSlot = static_cast<EnRTVSlot>(enRTVSlot_GBuffer0 + index);
			const EnSRVSlot srvSlot = static_cast<EnSRVSlot>(enSRVSlot_GBuffer0 + index);
			m_renderTargets[index].Initialize(core::enMemoryCategory_Render, descriptorHeaps.GetRTV(rtvSlot), descriptorHeaps.GetSRVCpuHandle(srvSlot), descriptorHeaps.GetSRVGpuHandle(srvSlot));
			m_rtvs[index] = descriptorHeaps.GetRTV(rtvSlot);
		}
	}


	void GBuffer::SetSize(RenderContext& renderContext, UINT width, UINT height)
	{
		if (width == m_width && height == m_height) return;

		// 前のフレームのコマンドが今の描き先を読んでいるかもしれないため、手放す前に待つ
		renderContext.WaitForGpu();
		for (UINT index = 0; index < enGBufferTarget_Num; ++index)
		{
			m_renderTargets[index].Create(renderContext, FORMATS[index], width, height);
		}
		m_width  = width;
		m_height = height;
	}


	void GBuffer::Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
	{
		for (RenderTarget& renderTarget : m_renderTargets)
		{
			renderTarget.Transition(commandList, before, after);
		}
	}


	DXGI_FORMAT GBuffer::GetFormat(EnGBufferTarget target)
	{
		return FORMATS[target];
	}
} // namespace fangEngine::render
