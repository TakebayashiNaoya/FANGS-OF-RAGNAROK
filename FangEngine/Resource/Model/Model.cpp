/**
 * @file Model.cpp
 * @brief モデルの実装
 */
#include "Model.h"
#include "Core/IResourceFinder.h"
#include "Render/RenderContext.h"


namespace fangEngine::resource
{
	namespace
	{
		const std::filesystem::path WHITE_TEXTURE_KEY       = L"<white>";       // 空のパスで白を作るときの鍵
		const std::filesystem::path FLAT_NORMAL_TEXTURE_KEY = L"<flat normal>"; // 空のパスで平らな法線を作るときの鍵
	}


	void Model::Load(const std::filesystem::path& path, const core::IResourceFinder&)
	{
		ModelData modelData(m_memory);
		LoadModel(path, modelData);

		// テクスチャのコピーを1回でGPUに流す
		// Texture::Initializeはコピーを積むだけで、EndUploadが流して待つまで中身が入らないため。
		if (m_renderContext.BeginUpload() == false) return;
		Initialize(modelData);
		if (m_renderContext.EndUpload() == false) return;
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

			// ベースカラーのテクスチャを作るか、すでに作ったテクスチャを返す
			mesh.baseColorTexture = GetOrCreateTexture(meshData.baseColorTexturePath, DefaultTexture::White);

			// 透明度のテクスチャを作るか、すでに作ったテクスチャを返す
			mesh.alphaTexture = GetOrCreateTexture(meshData.alphaTexturePath, DefaultTexture::White);

			// 法線のテクスチャを作るか、すでに作ったテクスチャを返す
			mesh.normalTexture = GetOrCreateTexture(meshData.normalTexturePath, DefaultTexture::FlatNormal);
		}
	}



	const Texture* Model::GetOrCreateTexture(const std::filesystem::path& path, DefaultTexture defaultTexture)
	{
		// パスが空なら、作るテクスチャごとに別の鍵にする
		std::filesystem::path key = path;
		if (path.empty()) {
			if (defaultTexture == DefaultTexture::White) {
				key = WHITE_TEXTURE_KEY;
			}
			else {
				key = FLAT_NORMAL_TEXTURE_KEY;
			}
		}

		// 返り値は「要素を指すイテレータ」と「今作ったか（bool）」の組
		const auto [textureIterator, created] = m_textures.try_emplace(key);

		// 今作っていなければ（すでにあれば）そのまま返す
		if (created == false) return &textureIterator->second;

		// 今作った場合、テクスチャを作る
		TextureData textureData(m_memory);
		// パスが空なら、defaultTextureで選んだ1×1を作る
		if (path.empty())
		{
			textureData.format   = DXGI_FORMAT_R8G8B8A8_UNORM;
			textureData.width    = 1;
			textureData.height   = 1;
			textureData.mipCount = 1;
			textureData.pixels   = { 255, 255, 255, 255 }; // 白

			if (defaultTexture == DefaultTexture::FlatNormal) {
				textureData.format = DXGI_FORMAT_R8G8_UNORM;
				textureData.pixels = { 128, 128 }; // 平らな法線
			}
		}
		else
		{
			LoadTexture(path, textureData);
		}

		// GPU側のテクスチャを作る
		textureIterator->second.Initialize(m_renderContext, core::enMemoryCategory_Asset, textureData);

		return &textureIterator->second;
	}
} // namespace fangEngine::resource
