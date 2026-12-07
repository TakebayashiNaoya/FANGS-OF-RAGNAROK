/**
 * @file TextureData.h
 * @brief テクスチャのデータをまとめた構造体を定義するヘッダーファイル
 */
#pragma once
#include <d3d12.h>
#include <vector>
#include <filesystem>


namespace fangEngine::render
{
	/**
	 * @brief テクスチャのデータをまとめた構造体
	 */
	struct TextureData
	{
		DXGI_FORMAT format{};             // テクスチャのフォーマット
		UINT        width{};              // テクスチャの幅
		UINT        height{};             // テクスチャの高さ
		UINT        mipCount{};           // ミップマップの数
		std::vector<std::uint8_t> pixels; // テクスチャのピクセルデータ
	};


	/** @brief テクスチャを読み込む */
	bool LoadTexture(const std::filesystem::path& path, TextureData& textureData);
} // namespace fangEngine::render
