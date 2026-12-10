/**
 * @file Model.h
 * @brief モデルを管理するクラスのヘッダ
 */
#pragma once
#include <map>
#include "Core/Memory/MemoryObject.h"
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
		bool Initialize(RenderContext& renderContext, const ModelData& modelData);

		inline const std::vector<Mesh>& GetMeshes() const { return m_meshes; }

		/** @brief メッシュのバッファとテクスチャが取っているGPUのメモリの合計 */
		size_t GetGpuMemorySize() const;


	private:
		const Texture* GetOrCreateTexture(RenderContext& renderContext, const std::filesystem::path& path, DefaultTexture defaultTexture);


	private:
		// 同じパスは1枚だけ作る。
		// m_meshesがm_texturesを指しているため、m_texturesを後に消す必要がある。
		// メンバ変数は下から消えるため、m_meshesの上に宣言する。
		std::map<std::filesystem::path, Texture> m_textures;

		std::vector<Mesh> m_meshes; // メッシュの配列
	};
} // namespace fangEngine::render
