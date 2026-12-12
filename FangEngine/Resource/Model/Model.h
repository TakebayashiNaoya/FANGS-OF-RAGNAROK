/**
 * @file Model.h
 * @brief モデルを管理するクラスのヘッダ
 */
#pragma once
#include "Core/IResource.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"
#include "Render/Buffer/VertexBuffer.h"
#include "Render/Buffer/IndexBuffer.h"
#include "ModelData.h"
#include "Resource/Texture/Texture.h"


namespace fangEngine::resource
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
		render::VertexBuffer vertexBuffer;         // 頂点バッファ
		render::VertexBuffer skinVertexBuffer;     // 骨の番号と重みの頂点バッファ（骨のないモデルは作らない）
		render::IndexBuffer  indexBuffer;          // インデックスバッファ
		UINT                 indexCount{};         // インデックスの数
		AlphaMode            alphaMode{};          // アルファモード
		float                baseColorFactor[4]{}; // ベースカラーの係数
		const Texture*       baseColorTexture{};   // ベースカラーのテクスチャ（テクスチャのないメッシュは1×1の白）
		const Texture*       alphaTexture{};       // 透明度のテクスチャ（テクスチャのないメッシュは1×1の白）
		const Texture*       normalTexture{};      // 法線のテクスチャ（テクスチャのないメッシュは1×1の法線(0,0,1)）
	};


	/**
	 * @brief モデルを管理するクラス
	 */
	class Model : public core::IResource, public core::MemoryObject, private core::Noncopyable
	{
	public:
		/**
		 * @param memory テクスチャを読む間の置き場も、ここから取る
		 * @param renderContext バッファとテクスチャを作り、GPUに送るため
		 */
		Model(core::Memory& memory, render::RenderContext& renderContext)
			: m_memory(memory)
			, m_renderContext(renderContext)
			, m_textures(memory, core::enMemoryCategory_Asset, "Model")
			, m_meshes(memory, core::enMemoryCategory_Asset, "Model")
			, m_bones(memory, core::enMemoryCategory_Asset, "Model") {}

		/** @brief .fmodelを読み、GPUに送る */
		void Load(const std::filesystem::path& path, const core::IResourceFinder& finder) override;

		/** @brief 読んだモデルのデータからバッファとテクスチャを作る。Loadが呼ぶ */
		void Initialize(const ModelData& modelData);

		inline const core::Vector<Mesh>& GetMeshes() const { return m_meshes; }
		inline const core::Vector<ModelBone>& GetBones() const { return m_bones; }


	private:
		const Texture* GetOrCreateTexture(const std::filesystem::path& path, DefaultTexture defaultTexture);


	private:
		core::Memory&          m_memory;
		render::RenderContext& m_renderContext;

		// 同じパスは1枚だけ作る。
		// m_meshesがm_texturesを指しているため、m_texturesを後に消す必要がある。
		// メンバ変数は下から消えるため、m_meshesの上に宣言する。
		core::Map<std::filesystem::path, Texture> m_textures;

		core::Vector<Mesh>      m_meshes; // メッシュの配列
		core::Vector<ModelBone> m_bones;  // 骨の配列（骨のないモデルは空）
	};
} // namespace fangEngine::resource
