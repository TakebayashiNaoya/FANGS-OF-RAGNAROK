/**
 * @file Texture.h
 * @brief テクスチャを管理するクラス
 */
#pragma once
#include "Core/Memory/MemoryCounter.h"
#include "Core/Noncopyable.h"
#include "Resource/Texture/TextureData.h"
#include "Render/GpuResource.h"


namespace fangEngine::render
{
	class RenderContext;
} // namespace fangEngine::render


namespace fangEngine::resource
{
	/**
	 * @brief テクスチャを管理するクラス
	 */
	class Texture : private core::Noncopyable
	{
	public:
		void Initialize(render::RenderContext& renderContext, core::EnMemoryCategory category, const TextureData& textureData);

		inline D3D12_GPU_DESCRIPTOR_HANDLE GetGpuHandle() const { return m_gpuHandle; }


	private:
		struct UploadLayout;

		/** @brief DEFAULTのヒープにテクスチャを作る */
		void CreateTextureResource(render::RenderContext& renderContext, core::EnMemoryCategory category, const TextureData& textureData);

		/** @brief ミップごとの置き方をGPUに聞き、UPLOADのヒープに一時置き場を作る */
		void CreateUploadBuffer(render::RenderContext& renderContext, UploadLayout& uploadLayout, render::GpuResource& uploadBuffer);

		/** @brief 一時置き場にピクセルを1行ずつ写す */
		void CopyPixelsToUploadBuffer(ID3D12Resource* uploadBuffer, const UploadLayout& uploadLayout, const TextureData& textureData);

		/** @brief 一時置き場からのコピーと、シェーダーが読む状態への切り替えを積む */
		void RecordCopy(ID3D12GraphicsCommandList* commandList, ID3D12Resource* uploadBuffer, const UploadLayout& uploadLayout);

		/** @brief シェーダーが読むSRVを作る */
		void CreateShaderResourceView(render::RenderContext& renderContext, const TextureData& textureData);


	private:
		render::GpuResource         m_resource;    // 色のデータを入れるテクスチャ
		D3D12_GPU_DESCRIPTOR_HANDLE m_gpuHandle{}; // シェーダーがSRVを探す場所
	};
} // namespace fangEngine::resource
