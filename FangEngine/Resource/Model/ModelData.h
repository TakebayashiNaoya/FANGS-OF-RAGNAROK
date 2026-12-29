/**
 * @file ModelData.h
 * @brief モデルのデータをまとめた構造体を定義するヘッダーファイル。
 */
#pragma once
#include <d3d12.h>
#include <cstdint>
#include <filesystem>

#include "Core/Math/Matrix.h"
#include "Core/Memory/StlAllocator.h"


namespace fangEngine::resource
{
	// 1つのモデルの骨の上限。骨の行列を物ごとの定数バッファで渡すため、4KBに収める
	inline constexpr std::uint32_t MAX_BONE_COUNT = 64;
	// 1つのモデルのメッシュの上限。マテリアルの値を物ごとに固定の配列で持つため
	inline constexpr std::uint32_t MAX_MESH_COUNT = 16;
	// マテリアルの名前の長さの上限。メッシュに固定の配列で持つため
	inline constexpr size_t MAX_MATERIAL_NAME_LENGTH = 31;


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
	 * @brief 頂点を動かす骨の番号と重みをまとめた構造体。
	 * @details .fmodelの1頂点をそのまま写すため、並びは.fmodelと同じにする。
	 */
	struct SkinVertex
	{
		std::uint8_t boneIndices[4]; // 頂点を動かす骨の番号
		float        boneWeights[4]; // 骨ごとの重み。合計が1になる
	};
	static_assert(sizeof(SkinVertex) == 20, ".fmodelのスキンの頂点は20バイト");


	/**
	 * @brief 骨1本の名前と逆バインド行列をまとめた構造体。
	 */
	struct ModelBone
	{
		static constexpr size_t MAX_NAME_LENGTH = 31;

		char         name[MAX_NAME_LENGTH + 1]{}; // 骨の名前。アニメの骨格と名前で対応させる
		core::Matrix inverseBind;                 // モデルの空間から骨の空間へ戻す行列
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
			: vertices(allocator), skinVertices(allocator), indices(allocator)
		{}

		core::Vector<ModelVertex>  vertices;            // 頂点の配列
		core::Vector<SkinVertex>   skinVertices;        // 骨の番号と重みの配列（骨のないモデルは空）
		core::Vector<std::uint8_t> indices;             // インデックスの配列
		DXGI_FORMAT               indexFormat{};        // インデックスのフォーマット
		UINT                      indexCount{};         // インデックスの数
		AlphaMode                 alphaMode{};          // アルファモード
		float                     baseColorFactor[4]{}; // ベースカラーの係数
		std::filesystem::path     baseColorTexturePath; // ベースカラーのテクスチャのパス（空ならテクスチャなし）
		std::filesystem::path     alphaTexturePath;     // 透明度のテクスチャのパス（空ならテクスチャなし）
		std::filesystem::path     normalTexturePath;    // 法線のテクスチャのパス（空ならテクスチャなし）
		std::filesystem::path     metallicRoughnessTexturePath;                // metallicRoughnessのテクスチャのパス
		char                      materialName[MAX_MATERIAL_NAME_LENGTH + 1]{}; // マテリアルの名前
		float                     metallicFactor{};                            // 金属らしさの係数
		float                     roughnessFactor{};                           // 表面の粗さの係数
	};


	/**
	 * @brief モデルのデータをまとめた構造体。
	 */
	struct ModelData
	{
		// 読む間だけ持つため、アセットではなくその他で数える
		explicit ModelData(core::Memory& memory) : 
			meshes(memory, core::enMemoryCategory_Other, "Load"),
			bones(memory, core::enMemoryCategory_Other, "Load")
		{}

		core::Vector<MeshData>  meshes; // メッシュの配列
		core::Vector<ModelBone> bones;  // 骨の配列（骨のないモデルは空）
	};


	/** @brief .fmodelを読み込む。 */
	void LoadModel(const std::filesystem::path& path, ModelData& modelData);
} // namespace fangEngine::resource
