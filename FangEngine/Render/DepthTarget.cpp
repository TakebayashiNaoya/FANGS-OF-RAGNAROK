/**
 * @file DepthTarget.cpp
 * @brief 深度を書き、あとのパスでシェーダーから読む描き先を持つクラスの実装
 */
#include "DepthTarget.h"

#include "Core/Log.h"

#include "RenderContext.h"


namespace fangEngine::render
{
	namespace
	{
		// リソースとSRVの形式の組
		struct DepthTargetFormats
		{
			DXGI_FORMAT	resource;
			DXGI_FORMAT	srv;
		};

		/**
		 * @brief DSVの形式から、リソースとSRVの形式を返す
		 * 同じリソースをDSVとSRVの両方で見るため、リソースは型なしで作る。
		 */
		DepthTargetFormats GetDepthTargetFormats(DXGI_FORMAT dsvFormat)
		{
			if (dsvFormat == DXGI_FORMAT_D32_FLOAT) return DepthTargetFormats{ DXGI_FORMAT_R32_TYPELESS, DXGI_FORMAT_R32_FLOAT };
			if (dsvFormat == DXGI_FORMAT_D16_UNORM) return DepthTargetFormats{ DXGI_FORMAT_R16_TYPELESS, DXGI_FORMAT_R16_UNORM };
			core::Fatal(L"深度の描き先の形式は、D32_FLOATかD16_UNORMにしてください。");
		}
	}


	void DepthTarget::Create(RenderContext& renderContext, const DepthTargetDesc& desc)
	{
		if (desc.sliceCount == 0 || desc.sliceCount > MAX_SLICE_COUNT) core::Fatal(L"深度の描き先のスライスの数が、1からMAX_SLICE_COUNTの間にありません。");

		const DepthTargetFormats formats = GetDepthTargetFormats(desc.format);

		D3D12_RESOURCE_DESC resourceDesc{};
		resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		resourceDesc.Width = desc.width;
		resourceDesc.Height = desc.height;
		resourceDesc.DepthOrArraySize = static_cast<UINT16>(desc.sliceCount);
		resourceDesc.MipLevels = 1;
		resourceDesc.Format = formats.resource;
		resourceDesc.SampleDesc.Count = 1;
		resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

		D3D12_CLEAR_VALUE clearValue{};
		clearValue.Format = desc.format;
		clearValue.DepthStencil.Depth = 1.0f;

		HRESULT createResourceResult = renderContext.CreateResource(core::enMemoryCategory_Render, D3D12_HEAP_TYPE_DEFAULT, resourceDesc, desc.initialState, &clearValue, m_resource);
		core::FatalIfFailed(createResourceResult, L"深度の描き先の作成に失敗しました。");

		// スライスごとにDSVを書く
		const DescriptorHeaps& descriptorHeaps = renderContext.GetDescriptorHeaps();
		for (std::uint32_t sliceIndex = 0; sliceIndex < desc.sliceCount; ++sliceIndex) {
			D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
			dsvDesc.Format = desc.format;
			dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
			dsvDesc.Texture2DArray.MipSlice = 0;
			dsvDesc.Texture2DArray.FirstArraySlice = sliceIndex;
			dsvDesc.Texture2DArray.ArraySize = 1;
			m_dsvHandles[sliceIndex] = descriptorHeaps.GetDSVHandle(static_cast<EnDSVSlot>(desc.firstDSVSlot + sliceIndex));
			renderContext.GetDevice()->CreateDepthStencilView(m_resource.Get(), &dsvDesc, m_dsvHandles[sliceIndex]);
		}

		// 全部のスライスを1つのSRVで読む
		m_srvHandle = descriptorHeaps.GetSRVGpuHandle(desc.srvSlot);
		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
		srvDesc.Format = formats.srv;
		srvDesc.ViewDimension = desc.srvDimension;
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		if (desc.srvDimension == D3D12_SRV_DIMENSION_TEXTURE2DARRAY) {
			srvDesc.Texture2DArray.MipLevels = 1;
			srvDesc.Texture2DArray.FirstArraySlice = 0;
			srvDesc.Texture2DArray.ArraySize = desc.sliceCount;
		}
		else {
			srvDesc.Texture2D.MipLevels = 1;
		}
		renderContext.GetDevice()->CreateShaderResourceView(m_resource.Get(), &srvDesc, descriptorHeaps.GetSRVCpuHandle(desc.srvSlot));

		m_state = desc.initialState;
	}


	void DepthTarget::Transition(ID3D12GraphicsCommandList* commandList, D3D12_RESOURCE_STATES after)
	{
		if (after == m_state) return;

		D3D12_RESOURCE_BARRIER resourceBarrier{};
		resourceBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		resourceBarrier.Transition.pResource = m_resource.Get();
		resourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		resourceBarrier.Transition.StateBefore = m_state;
		resourceBarrier.Transition.StateAfter = after;
		commandList->ResourceBarrier(1, &resourceBarrier);
		m_state = after;
	}
} // namespace fangEngine::render
