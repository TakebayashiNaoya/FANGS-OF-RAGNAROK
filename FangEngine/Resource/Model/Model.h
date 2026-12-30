/**
 * @file Model.h
 * @brief モデルを管理するクラスのヘッダ
 */
#pragma once
#include <filesystem>

#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"

#include "Resource/ResourceBank.h"
#include "ModelData.h"

#include "Render/Buffer/VertexBuffer.h"
#include "Render/Buffer/IndexBuffer.h"
#include "Resource/Texture/Texture.h"


namespace fangEngine::resource
{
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
		const Texture*       baseColorTexture{};   // ベースカラーのテクスチャ
		const Texture*       alphaTexture{};       // 透明度のテクスチャ
		const Texture*       normalTexture{};      // 法線のテクスチャ
		const Texture*       metallicRoughnessTexture{};                  // metallicRoughnessのテクスチャ
		char                 materialName[MAX_MATERIAL_NAME_LENGTH + 1]{}; // マテリアルの名前
		float                metallicFactor{};                            // 金属らしさの係数。metallicRoughnessのテクスチャのBに掛ける
		float                roughnessFactor{};                           // 表面の粗さの係数。metallicRoughnessのテクスチャのGに掛ける
	};


	/**
	 * @brief モデルを管理するクラス
	 */
	class Model : public core::MemoryObject, private core::Noncopyable
	{
	public:
		/**
		 * @param memory モデルを読む間の置き場も、ここから取る
		 * @param renderContext バッファを作るため
		 */
		Model(core::Memory& memory, render::RenderContext& renderContext)
			: m_memory(memory)
			, m_renderContext(renderContext)
			, m_meshes(memory, core::enMemoryCategory_Asset, "Model")
			, m_bones(memory, core::enMemoryCategory_Asset, "Model") {}

		/** @brief .fmodelを読んでバッファを作り、テクスチャを先に読んだ物から引く */
		void Load(const std::filesystem::path& path, const TextureBank& textureBank);

		/** @brief 読んだモデルのデータからバッファを作る。Loadが呼ぶ */
		void Initialize(const ModelData& modelData);

		inline const core::Vector<Mesh>& GetMeshes() const { return m_meshes; }
		inline const core::Vector<ModelBone>& GetBones() const { return m_bones; }


	private:
		core::Memory&          m_memory;
		render::RenderContext& m_renderContext;

		core::Vector<Mesh>      m_meshes; // メッシュの配列
		core::Vector<ModelBone> m_bones;  // 骨の配列（骨のないモデルは空）
	};


	/**
	 * @brief .fmodelのモデルを持つバンク
	 */
	class ModelBank : public ResourceBank<Model>
	{
	public:
		ModelBank(core::Memory& memory, render::RenderContext& renderContext, const TextureBank& textureBank)
			: ResourceBank(memory), m_renderContext(renderContext), m_textureBank(textureBank) {}

		const wchar_t* GetExtension() const override { return L".fmodel"; }
		void Load(const std::filesystem::path& path) override;


	private:
		render::RenderContext& m_renderContext;
		const TextureBank&     m_textureBank;
	};
} // namespace fangEngine::resource
