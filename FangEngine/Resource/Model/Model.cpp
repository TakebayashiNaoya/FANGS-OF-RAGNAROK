/**
 * @file Model.cpp
 * @brief モデルの実装
 */
#include "Model.h"

#include <cstring>

#include "Render/RenderContext.h"


namespace fangEngine::resource
{
	void Model::Load(const std::filesystem::path& path, const TextureBank& textureBank)
	{
		ModelData modelData(m_memory);
		LoadModel(path, modelData);
		Initialize(modelData);

		// テクスチャは先に読んだ物から引く
		for (size_t i = 0; i < modelData.meshes.size(); ++i) {
			const MeshData& meshData = modelData.meshes[i];
			Mesh& mesh = m_meshes[i];
			const Texture& baseColorTexture = textureBank.Find(meshData.baseColorTexturePath);
			const Texture& alphaTexture     = textureBank.Find(meshData.alphaTexturePath);
			const Texture& normalTexture    = textureBank.Find(meshData.normalTexturePath);
			const Texture& metallicRoughnessTexture = textureBank.Find(meshData.metallicRoughnessTexturePath);
			mesh.baseColorTexture = &baseColorTexture;
			mesh.alphaTexture     = &alphaTexture;
			mesh.normalTexture    = &normalTexture;
			mesh.metallicRoughnessTexture = &metallicRoughnessTexture;
		}
	}


	void Model::Initialize(const ModelData& modelData)
	{
		// resizeは配列を広げるときに中身を新しい場所へ移す処理を含むが、
		// Meshはコピー禁止のVertexBufferを持ち、移せずにコンパイルが通らないため、
		// サイズを指定して配列を作る。
		m_meshes = core::Vector<Mesh>(modelData.meshes.size(), m_meshes.get_allocator());
		m_bones.assign(modelData.bones.begin(), modelData.bones.end());

		// CPU側のモデルデータをGPU側のバッファに写す
		for (size_t i = 0; i < modelData.meshes.size(); ++i)
		{
			// メッシュのデータを取得
			const MeshData& meshData = modelData.meshes[i];
			Mesh& mesh = m_meshes[i];

			// 頂点バッファを作る
			mesh.vertexBuffer.Initialize(
				m_renderContext,
				core::enMemoryCategory_Asset,
				meshData.vertices.data(),
				static_cast<UINT>(meshData.vertices.size() * sizeof(ModelVertex)),
				sizeof(ModelVertex)
			);

			// 骨のあるモデルだけ、骨の番号と重みの頂点バッファを作る
			if (meshData.skinVertices.empty() == false) {
				mesh.skinVertexBuffer.Initialize(
					m_renderContext,
					core::enMemoryCategory_Asset,
					meshData.skinVertices.data(),
					static_cast<UINT>(meshData.skinVertices.size() * sizeof(SkinVertex)),
					sizeof(SkinVertex)
				);
			}

			// インデックスバッファを作る
			mesh.indexBuffer.Initialize(
				m_renderContext,
				core::enMemoryCategory_Asset,
				meshData.indices.data(),
				static_cast<UINT>(meshData.indices.size()),
				meshData.indexFormat
			);

			// インデックスの数を保存
			mesh.indexCount = meshData.indexCount;

			// アルファモードとベースカラーの係数を保存
			mesh.alphaMode = meshData.alphaMode;
			mesh.baseColorFactor[0] = meshData.baseColorFactor[0];
			mesh.baseColorFactor[1] = meshData.baseColorFactor[1];
			mesh.baseColorFactor[2] = meshData.baseColorFactor[2];
			mesh.baseColorFactor[3] = meshData.baseColorFactor[3];

			// マテリアルの名前とmetallic・roughnessの係数を保存
			std::memcpy(mesh.materialName, meshData.materialName, sizeof(mesh.materialName));
			mesh.metallicFactor  = meshData.metallicFactor;
			mesh.roughnessFactor = meshData.roughnessFactor;
		}
	}


	/************************************/


	void ModelBank::Load(const std::filesystem::path& path)
	{
		std::unique_ptr<Model> model(new (GetMemory(), core::enMemoryCategory_Asset, "Model") Model(GetMemory(), m_renderContext));
		model->Load(path, m_textureBank);
		Register(path, std::move(model));
	}
} // namespace fangEngine::resource
