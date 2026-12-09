/**
 * @file Texture.h
 * @brief テクスチャを管理するクラス
 */
#pragma once
#include <wrl/client.h>
#include "Core/Noncopyable.h"
#include "Render/TextureData.h"


namespace fangEngine::render
{
	// 前方宣言
	class RenderContext;


	/**
	 * @brief テクスチャを管理するクラス
	 */
	class Texture : private core::Noncopyable
	{
	public:
		bool Initialize(RenderContext& renderContext, const TextureData& textureData);

		inline D3D12_GPU_DESCRIPTOR_HANDLE GetGpuHandle() const { return m_gpuHandle; }
		inline size_t GetGpuMemorySize() const { return m_gpuMemorySize; }


	private:
		struct UploadLayout;

		/** @brief DEFAULTのヒープにテクスチャを作る */
		bool CreateTextureResource(ID3D12Device* device, const TextureData& textureData);

		/** @brief ミップごとの置き方をGPUに聞き、UPLOADのヒープに一時置き場を作る */
		bool CreateUploadBuffer(ID3D12Device* device, UploadLayout& uploadLayout, Microsoft::WRL::ComPtr<ID3D12Resource>& uploadBuffer);

		/** @brief 一時置き場にピクセルを1行ずつ写す */
		bool CopyPixelsToUploadBuffer(ID3D12Resource* uploadBuffer, const UploadLayout& uploadLayout, const TextureData& textureData);

		/** @brief 一時置き場からのコピーと、シェーダーが読む状態への切り替えを積む */
		void RecordCopy(ID3D12GraphicsCommandList* commandList, ID3D12Resource* uploadBuffer, const UploadLayout& uploadLayout);

		/** @brief シェーダーが読むSRVを作る */
		bool CreateShaderResourceView(RenderContext& renderContext, const TextureData& textureData);


	private:
		Microsoft::WRL::ComPtr<ID3D12Resource> m_resource; // 色のデータを入れるテクスチャ
		D3D12_GPU_DESCRIPTOR_HANDLE            m_gpuHandle{}; // シェーダーがSRVを探す場所
		size_t                                 m_gpuMemorySize = 0;
	};
} // namespace fangEngine::render
