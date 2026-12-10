/**
 * @file Model.h
 * @brief モデルを管理するクラスのヘッダ
 */
#pragma once
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ModelData.h"
#include "Texture.h"


namespace fangEngine::render
{
	/**
	 * @brief デフォルトのテクスチャの種類
	 */
	enum class DefaultTexture
	{
		White,
		FlatNormal
	};


	/**
	 * @brief メッシュ1つ分描くのに要るものを持つ構造体
	 */
	struct Mesh
	{
		VertexBuffer   vertexBuffer;         // 頂点バッファ
		IndexBuffer    indexBuffer;          // インデックスバッファ
		UINT           indexCount{};         // インデックスの数
		AlphaMode      alphaMode{};          // アルファモード
		float          baseColorFactor[4]{}; // ベースカラーの係数
		const Texture* baseColorTexture{};   // ベースカラーのテクスチャ（テクスチャのないメッシュは1×1の白）
		const Texture* alphaTexture{};       // 透明度のテクスチャ（テクスチャのないメッシュは1×1の白）
		const Texture* normalTexture{};      // 法線のテクスチャ（テクスチャのないメッシュは1×1の法線(0,0,1)）
	};


	/**
	 * @brief モデルを管理するクラス
	 */
	class Model : public core::MemoryObject, private core::Noncopyable
	{
	public:
		/** @param memory テクスチャを読む間の置き場も、ここから取る */
		explicit Model(core::Memory& memory)
			: m_memory(memory)
			, m_textures(memory, core::enMemoryCategory_Asset, "Model")
			, m_meshes(memory, core::enMemoryCategory_Asset, "Model") {}

		bool Initialize(RenderContext& renderContext, const ModelData& modelData);

		inline const core::Vector<Mesh>& GetMeshes() const { return m_meshes; }

		/** @brief メッシュのバッファとテクスチャが取っているGPUのメモリの合計 */
		size_t GetGpuMemorySize() const;


	private:
		const Texture* GetOrCreateTexture(RenderContext& renderContext, const std::filesystem::path& path, DefaultTexture defaultTexture);


	private:
		core::Memory& m_memory;

		// 同じパスは1枚だけ作る。
		// m_meshesがm_texturesを指しているため、m_texturesを後に消す必要がある。
		// メンバ変数は下から消えるため、m_meshesの上に宣言する。
		core::Map<std::filesystem::path, Texture> m_textures;

		core::Vector<Mesh> m_meshes; // メッシュの配列
	};
} // namespace fangEngine::render
