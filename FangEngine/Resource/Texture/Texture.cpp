/**
 * @file Texture.cpp
 * @brief テクスチャを管理するクラスの実装
 */
#include "Texture.h"

#include <vector>
#include <cstring>
#include <utility>

#include "Core/Log.h"

#include "Render/RenderContext.h"


namespace fangEngine::resource
{
	struct Texture::UploadLayout
	{
		std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> footprints;           // ミップごとの置き場所と行の幅
		std::vector<UINT>                               rowCounts;            // ミップごとの行の数
		std::vector<UINT64>                             rowSizes;             // ミップごとの1行のバイト数
		UINT64                                          uploadBufferSize = 0; // 一時置き場の全体のバイト数
	};


	void Texture::Load(const std::filesystem::path& path)
	{
		TextureData textureData(m_memory);
		LoadTexture(path, textureData);

		// 1枚ずつ送り、終わるまで待つ
		// まとめて送っても、測ると起動のときに約0.75msしか縮まなかったため。
		if (m_renderContext.BeginUpload() == false) return;
		Initialize(textureData);
		if (m_renderContext.EndUpload() == false) return;
	}


	void Texture::Initialize(const TextureData& textureData)
	{
		CreateTextureResource(textureData);

		UploadLayout uploadLayout;
		render::GpuResource uploadBuffer;
		CreateUploadBuffer(uploadLayout, uploadBuffer);
		CopyPixelsToUploadBuffer(uploadBuffer.Get(), uploadLayout, textureData);

		RecordCopy(m_renderContext.GetCommandList(), uploadBuffer.Get(), uploadLayout);

		// 一時置き場をGPUがコピーしている途中で消すと、消えたメモリを読んでしまうため、GPUの処理が終わるまで保持する
		m_renderContext.KeepUntilUploaded(std::move(uploadBuffer));

		CreateShaderResourceView(textureData);
	}


	void Texture::CreateTextureResource(const TextureData& textureData)
	{
		// テクスチャバッファの作成
		D3D12_RESOURCE_DESC resourceDesc{};
		resourceDesc.Dimension        = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		resourceDesc.Width            = textureData.width;
		resourceDesc.Height           = textureData.height;
		resourceDesc.DepthOrArraySize = 1;
		resourceDesc.MipLevels        = textureData.mipCount;
		resourceDesc.Format           = textureData.format;
		resourceDesc.SampleDesc.Count = 1;
		HRESULT createTextureResult = m_renderContext.CreateResource(core::enMemoryCategory_Asset, D3D12_HEAP_TYPE_DEFAULT, resourceDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, m_resource);
		core::FatalIfFailed(createTextureResult, L"テクスチャバッファの作成に失敗しました。");
	}


	void Texture::CreateUploadBuffer(UploadLayout& uploadLayout, render::GpuResource& uploadBuffer)
	{
		// テクスチャの一時置き場の大きさと、ミップごとの置き方をGPUに聞く。
		// GPUは1行の幅を256バイトの倍数でしか読まないため、.ddsのバイト数のままでは置けない。
		// BC圧縮は4×4ピクセルを16バイトの塊にするため、行と1行のバイト数は塊で数える（4096の段は16,384バイトの行が1,024行）。
		const D3D12_RESOURCE_DESC resourceDesc = m_resource.Get()->GetDesc();
		uploadLayout.footprints.resize(resourceDesc.MipLevels);
		uploadLayout.rowCounts.resize(resourceDesc.MipLevels);
		uploadLayout.rowSizes.resize(resourceDesc.MipLevels);
		m_renderContext.GetDevice()->GetCopyableFootprints(&resourceDesc, 0, resourceDesc.MipLevels, 0, uploadLayout.footprints.data(), uploadLayout.rowCounts.data(), uploadLayout.rowSizes.data(), &uploadLayout.uploadBufferSize);

		// テクスチャの一時置き場を作る。読み終えると捨てるため、その他で数える
		D3D12_RESOURCE_DESC uploadBufferDesc{};
		uploadBufferDesc.Dimension        = D3D12_RESOURCE_DIMENSION_BUFFER;
		uploadBufferDesc.Width            = uploadLayout.uploadBufferSize;
		uploadBufferDesc.Height           = 1;
		uploadBufferDesc.DepthOrArraySize = 1;
		uploadBufferDesc.MipLevels        = 1;
		uploadBufferDesc.Format           = DXGI_FORMAT_UNKNOWN;
		uploadBufferDesc.SampleDesc.Count = 1;
		uploadBufferDesc.Layout           = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		HRESULT createUploadBufferResult = m_renderContext.CreateResource(core::enMemoryCategory_Other, D3D12_HEAP_TYPE_UPLOAD, uploadBufferDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, uploadBuffer);
		core::FatalIfFailed(createUploadBufferResult, L"テクスチャの一時置き場の作成に失敗しました。");
	}


	void Texture::CopyPixelsToUploadBuffer(ID3D12Resource* uploadBuffer, const UploadLayout& uploadLayout, const TextureData& textureData)
	{
		// 一時置き場にピクセルを写す。
		// CPUから書けるよう、一時置き場をCPUのアドレスに見えるようにする（Map）。
		std::uint8_t* mappedData = nullptr;
		D3D12_RANGE readRange{};
		HRESULT mapResult = uploadBuffer->Map(0, &readRange, reinterpret_cast<void**>(&mappedData));
		core::FatalIfFailed(mapResult, L"テクスチャの一時置き場のマップに失敗しました。");

		// .ddsでは行がすき間なく並ぶが、一時置き場では1行がRowPitchの幅（256の倍数）を取る。
		// 並びの幅が違うため、1回のmemcpyでは写せず、1行ずつ置き直す。
		// BC圧縮は4×4ピクセルを16バイトの塊にするため、解像度が4096×4096の段は、1024×1024の塊が並ぶ。
		// 1行のバイト数は1024個×16バイト＝16,384バイトで、1行の幅はRowPitchの16,384バイト。（256の倍数なので問題なし）
		// 解像度が64×64未満の場合、一行が256バイト未満になるため、RowPitchを256バイトにそろえ、先頭を256バイトの倍数に置く必要がある。
		const std::uint8_t* source = textureData.pixels.data(); // .ddsのピクセルの、次に写す位置
		// ミップの段を大きい順（4096、2048、…、1）に回す
		for (UINT mipIndex = 0; mipIndex < textureData.mipCount; mipIndex++)
		{
			// この段の、一時置き場での始まり（Offset）と行の幅（RowPitch）
			const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& footprint = uploadLayout.footprints[mipIndex];
			// この段の行を上から回す
			for (UINT rowIndex = 0; rowIndex < uploadLayout.rowCounts[mipIndex]; rowIndex++)
			{
				// 写し先は、段の始まりから「行の番号×RowPitch」先。
				// 写し元は、1行写すごとに「.ddsの1行のバイト数」だけ進める。
				std::memcpy(mappedData + footprint.Offset + rowIndex * footprint.Footprint.RowPitch, source, uploadLayout.rowSizes[mipIndex]);
				source += uploadLayout.rowSizes[mipIndex];
			}
		}
		// 書き終えたため、CPUのアドレスから外す
		uploadBuffer->Unmap(0, nullptr);
	}


	void Texture::RecordCopy(ID3D12GraphicsCommandList* commandList, ID3D12Resource* uploadBuffer, const UploadLayout& uploadLayout)
	{
		// 一時置き場からテクスチャへのコピーを、段ごとにリストへ予約する
		for (UINT mipIndex = 0; mipIndex < uploadLayout.footprints.size(); mipIndex++)
		{
			D3D12_TEXTURE_COPY_LOCATION copyDestination{}; // 写し先：m_resourceのmipIndex段目
			copyDestination.pResource        = m_resource.Get();
			copyDestination.Type             = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
			copyDestination.SubresourceIndex = mipIndex;

			D3D12_TEXTURE_COPY_LOCATION copySource{}; // 写し元：一時置き場の、この段の置き場所
			copySource.pResource       = uploadBuffer;
			copySource.Type            = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
			copySource.PlacedFootprint = uploadLayout.footprints[mipIndex];

			commandList->CopyTextureRegion(&copyDestination, 0, 0, 0, &copySource, nullptr);
		}

		// m_resourceを「コピーの書き込み先」から「シェーダーが読む物」に切り替える
		D3D12_RESOURCE_BARRIER resourceBarrier{};
		resourceBarrier.Type                   = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		resourceBarrier.Transition.pResource   = m_resource.Get();
		resourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		resourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
		resourceBarrier.Transition.StateAfter  = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
		commandList->ResourceBarrier(1, &resourceBarrier);
	}


	void Texture::CreateShaderResourceView(const TextureData& textureData)
	{
		// シェーダーがテクスチャを読むための窓口（SRV）を作る
		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle{};
		m_renderContext.GetDescriptorHeaps().AllocateSRV(&cpuHandle, &m_gpuHandle);

		D3D12_SHADER_RESOURCE_VIEW_DESC shaderResourceViewDesc{};
		shaderResourceViewDesc.Format                  = textureData.format;
		shaderResourceViewDesc.ViewDimension           = D3D12_SRV_DIMENSION_TEXTURE2D;
		shaderResourceViewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		shaderResourceViewDesc.Texture2D.MipLevels     = textureData.mipCount;
		m_renderContext.GetDevice()->CreateShaderResourceView(m_resource.Get(), &shaderResourceViewDesc, cpuHandle);
	}


	/************************************/


	void TextureBank::Load(const std::filesystem::path& path)
	{
		std::unique_ptr<Texture> texture(new (GetMemory(), core::enMemoryCategory_Asset, "Texture") Texture(GetMemory(), m_renderContext));
		texture->Load(path);
		Register(path, std::move(texture));
	}
} // namespace fangEngine::resource

