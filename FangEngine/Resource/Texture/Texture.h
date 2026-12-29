/**
 * @file Texture.h
 * @brief テクスチャを管理するクラス
 */
#pragma once
#include <filesystem>

#include "Core/Memory/MemoryCounter.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"

#include "Resource/ResourceBank.h"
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
	class Texture : public core::MemoryObject, private core::Noncopyable
	{
	public:
		/**
		 * @param memory テクスチャを読む間の置き場も、ここから取る
		 * @param renderContext テクスチャを作り、GPUに送るため
		 */
		Texture(core::Memory& memory, render::RenderContext& renderContext) : m_memory(memory), m_renderContext(renderContext) {}

		/** @brief .ddsを読み、GPUに送り終えるまで待つ */
		void Load(const std::filesystem::path& path);

		inline D3D12_GPU_DESCRIPTOR_HANDLE GetGpuHandle() const { return m_gpuHandle; }


	private:
		struct UploadLayout;

		/** @brief 読んだデータからテクスチャを作り、コピーを積む */
		void Initialize(const TextureData& textureData);

		/** @brief DEFAULTのヒープにテクスチャを作る */
		void CreateTextureResource(const TextureData& textureData);

		/** @brief ミップごとの置き方をGPUに聞き、UPLOADのヒープに一時置き場を作る */
		void CreateUploadBuffer(UploadLayout& uploadLayout, render::GpuResource& uploadBuffer);

		/** @brief 一時置き場にピクセルを1行ずつ写す */
		void CopyPixelsToUploadBuffer(ID3D12Resource* uploadBuffer, const UploadLayout& uploadLayout, const TextureData& textureData);

		/** @brief 一時置き場からのコピーと、シェーダーが読む状態への切り替えを積む */
		void RecordCopy(ID3D12GraphicsCommandList* commandList, ID3D12Resource* uploadBuffer, const UploadLayout& uploadLayout);

		/** @brief シェーダーが読むSRVを作る */
		void CreateShaderResourceView(const TextureData& textureData);


	private:
		core::Memory&               m_memory;
		render::RenderContext&      m_renderContext;
		render::GpuResource         m_resource;    // 色のデータを入れるテクスチャ
		D3D12_GPU_DESCRIPTOR_HANDLE m_gpuHandle{}; // シェーダーがSRVを探す場所
	};


	/**
	 * @brief .ddsのテクスチャを持つバンク
	 */
	class TextureBank : public ResourceBank<Texture>
	{
	public:
		TextureBank(core::Memory& memory, render::RenderContext& renderContext) : ResourceBank(memory), m_renderContext(renderContext) {}

		const wchar_t* GetExtension() const override { return L".dds"; }
		void Load(const std::filesystem::path& path) override;


	private:
		render::RenderContext& m_renderContext;
	};
} // namespace fangEngine::resource
