/**
 * @file TextureData.h
 * @brief テクスチャのデータをまとめた構造体を定義するヘッダーファイル
 */
#pragma once
#include <d3d12.h>
#include <filesystem>

#include "Core/Memory/StlAllocator.h"


namespace fangEngine::resource
{
	/**
	 * @brief テクスチャのデータをまとめた構造体
	 */
	struct TextureData
	{
		// 読む間だけ持つため、アセットではなくその他で数える
		explicit TextureData(core::Memory& memory)
			: pixels(memory, core::enMemoryCategory_Other, "Load")
		{}

		DXGI_FORMAT format{};              // テクスチャのフォーマット
		UINT        width{};               // テクスチャの幅
		UINT        height{};              // テクスチャの高さ
		UINT        mipCount{};            // ミップマップの数
		core::Vector<std::uint8_t> pixels; // テクスチャのピクセルデータ
	};


	/** @brief テクスチャを読み込む */
	void LoadTexture(const std::filesystem::path& path, TextureData& textureData);
} // namespace fangEngine::resource
