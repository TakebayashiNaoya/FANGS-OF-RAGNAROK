/**
 * @file ModelData.h
 * @brief モデルのデータをまとめた構造体を定義するヘッダーファイル。
 */
#pragma once
#include <d3d12.h>
#include <filesystem>
#include "Core/Memory/StlAllocator.h"


namespace fangEngine::render
{
	/**
	 * @brief モデルの頂点情報をまとめた構造体。
	 * @details .fmodelの1頂点をそのまま写すため、並びは.fmodelと同じにする。
	 */
	struct ModelVertex
	{
		float position[3]; // 頂点の位置
		float normal[3];   // 頂点の法線
		float uv[2];       // 頂点のUV座標
		float secondUv[2]; // 頂点の2つ目のUV座標
		float tangent[4];  // 頂点の接線
	};


	/**
	 * @brief アルファモードの種類を表す列挙型。
	 * @details .fmodelの値をそのまま写すため、番号は.fmodelと同じにする。
	 */
	enum class AlphaMode : std::uint32_t
	{
		Opaque = 0, // 不透明
		Mask   = 1, // 透明度が半分より下の所を抜く
		Blend  = 2  // 後ろの色と混ぜる
	};


	/**
	 * @brief メッシュのデータをまとめた構造体。
	 */
	struct MeshData
	{
		// 頂点とインデックスを、メッシュの配列と同じ種類とタグで取る
		explicit MeshData(const core::Vector<MeshData>::allocator_type& allocator)
			: vertices(allocator), indices(allocator)
		{}

		core::Vector<ModelVertex>  vertices;            // 頂点の配列
		core::Vector<std::uint8_t> indices;             // インデックスの配列
		DXGI_FORMAT               indexFormat{};        // インデックスのフォーマット
		UINT                      indexCount{};         // インデックスの数
		AlphaMode                 alphaMode{};          // アルファモード
		float                     baseColorFactor[4]{}; // ベースカラーの係数
		std::filesystem::path     baseColorTexturePath; // ベースカラーのテクスチャのパス（空ならテクスチャなし）
		std::filesystem::path     alphaTexturePath;     // 透明度のテクスチャのパス（空ならテクスチャなし）
		std::filesystem::path     normalTexturePath;    // 法線のテクスチャのパス（空ならテクスチャなし）
	};


	/**
	 * @brief モデルのデータをまとめた構造体。
	 */
	struct ModelData
	{
		// 読む間だけ持つため、アセットではなくその他で数える
		explicit ModelData(core::Memory& memory) : 
			meshes(memory, core::enMemoryCategory_Other, "Load")
		{}

		core::Vector<MeshData> meshes; // メッシュの配列
	};


	/** @brief .fmodelを読み込む。 */
	bool LoadModel(const std::filesystem::path& path, ModelData& modelData);
} // namespace fangEngine::render
