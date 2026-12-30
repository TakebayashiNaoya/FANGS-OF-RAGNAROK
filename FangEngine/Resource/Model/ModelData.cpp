/**
 * @file ModelData.cpp
 * @brief モデルのデータをまとめた構造体を定義する実装
 */
#include "ModelData.h"

#include <fstream>
#include <cstring>

#include "Core/Log.h"


namespace fangEngine::resource
{
	namespace
	{
		const std::uint32_t MODEL_VERSION = 6; // .fmodelのバージョン

		// .fmodelのヘッダの構造体
		struct FileHeader
		{
			char magic[4];           // "FMDL"の印
			std::uint32_t version;   // .fmodelのバージョン
			std::uint32_t meshCount; // メッシュの数
			std::uint32_t boneCount; // 骨の数
		};

		// .fmodelのメッシュのヘッダの構造体
		struct MeshHeader
		{
			std::uint32_t vertexCount; // 頂点の数
			std::uint32_t indexCount;  // インデックスの数
			std::uint32_t indexSize;   // インデックスの1つのバイト数
		};

		// .fmodelのマテリアルのヘッダの構造体
		struct MaterialHeader
		{
			std::uint32_t alphaMode;  // アルファモード
			float baseColorFactor[4]; // ベースカラーの係数
		};

		// マテリアルの名前を、0で埋めた配列に読む
		void ReadMaterialName(std::ifstream& file, char (&materialName)[MAX_MATERIAL_NAME_LENGTH + 1])
		{
			std::uint32_t nameLength{};
			file.read(reinterpret_cast<char*>(&nameLength), sizeof(nameLength));
			if (nameLength > MAX_MATERIAL_NAME_LENGTH) { core::Fatal(L"マテリアルの名前が長すぎます。"); }
			file.read(materialName, nameLength);
		}

		// 名前を読み、.fmodelのフォルダからのパスにする
		void ReadTexturePath(std::ifstream& file, const std::filesystem::path& folder, std::filesystem::path& texturePath)
		{
			std::uint32_t pathLength{};
			file.read(reinterpret_cast<char*>(&pathLength), sizeof(pathLength));
			// テクスチャのない枠は変換で止めるため、空の名前は古い.fmodelか書き間違い
			if (pathLength == 0) {
				core::Fatal((L"テクスチャの名前が空の.fmodelです。" + folder.wstring()).c_str());
			}

			std::u8string path;
			path.resize(pathLength);
			file.read(reinterpret_cast<char*>(path.data()), path.size());
			texturePath = folder / std::filesystem::path(path);
		}
	}


	void LoadModel(const std::filesystem::path& path, ModelData& modelData)
	{
		// ファイルのヘッダを読み込む
		FileHeader header{};
		std::ifstream file(path, std::ios::binary);
		if (file.is_open() == false) {
			std::wstring message = L"モデルのファイルを開けませんでした。" + path.wstring();
			core::Fatal(message.c_str());
		}
		file.read(reinterpret_cast<char*>(&header), sizeof(header));
		if (std::memcmp(header.magic, "FMDL", 4) != 0) { core::Fatal(L"モデルの形式ではありません。"); }
		if (header.version != MODEL_VERSION) { core::Fatal(L"サポートされていないモデルバージョンです。"); }

		// 骨の名前と逆バインド行列を読み込む
		// 骨の行列は物ごとの定数バッファで渡すため、上限を超えたら止める
		// 名前は長さ（uint32）と文字列の並び。終わりの0はファイルにないため、0で埋めた配列に読む
		if (header.boneCount > MAX_BONE_COUNT) { core::Fatal(L"モデルの骨が多すぎます。"); }
		modelData.bones.resize(header.boneCount);
		for (ModelBone& bone : modelData.bones)
		{
			std::uint32_t nameLength{};
			file.read(reinterpret_cast<char*>(&nameLength), sizeof(nameLength));
			if (nameLength > ModelBone::MAX_NAME_LENGTH) { core::Fatal(L"骨の名前が長すぎます。"); }
			file.read(bone.name, nameLength);
			file.read(reinterpret_cast<char*>(&bone.inverseBind), sizeof(bone.inverseBind));
		}

		// .fmodelのフォルダを取得する
		const std::filesystem::path modelFolder = path.parent_path();

		// メッシュの数だけデータを読み込む
		// マテリアルの値は物ごとに固定の配列で持つため、上限を超えたら止める
		if (header.meshCount > MAX_MESH_COUNT) { core::Fatal(L"モデルのメッシュが多すぎます。"); }
		modelData.meshes.reserve(header.meshCount);
		for (std::uint32_t meshIndex = 0; meshIndex < header.meshCount; ++meshIndex)
		{
			MeshData& mesh = modelData.meshes.emplace_back(modelData.meshes.get_allocator());

			// メッシュのヘッダを読み込む
			MeshHeader meshHeader{};
			file.read(reinterpret_cast<char*>(&meshHeader), sizeof(meshHeader));

			// マテリアルのヘッダを読み込む
			MaterialHeader materialHeader{};
			file.read(reinterpret_cast<char*>(&materialHeader), sizeof(materialHeader));

			// マテリアルのデータを設定する
			mesh.alphaMode = static_cast<AlphaMode>(materialHeader.alphaMode);
			mesh.baseColorFactor[0] = materialHeader.baseColorFactor[0];
			mesh.baseColorFactor[1] = materialHeader.baseColorFactor[1];
			mesh.baseColorFactor[2] = materialHeader.baseColorFactor[2];
			mesh.baseColorFactor[3] = materialHeader.baseColorFactor[3];

			// ベースカラーのテクスチャのパスを読み込む
			ReadTexturePath(file, modelFolder, mesh.baseColorTexturePath);
			// 透明度のテクスチャのパスを読み込む
			ReadTexturePath(file, modelFolder, mesh.alphaTexturePath);
			// 法線のテクスチャのパスを読み込む
			ReadTexturePath(file, modelFolder, mesh.normalTexturePath);
			// metallicRoughnessのテクスチャのパスを読み込む
			ReadTexturePath(file, modelFolder, mesh.metallicRoughnessTexturePath);
			// マテリアルの名前を読み込む
			ReadMaterialName(file, mesh.materialName);
			// metallicとroughnessの係数を読み込む
			file.read(reinterpret_cast<char*>(&mesh.metallicFactor), sizeof(mesh.metallicFactor));
			file.read(reinterpret_cast<char*>(&mesh.roughnessFactor), sizeof(mesh.roughnessFactor));

			// メッシュのインデックス数を設定する
			mesh.indexCount = meshHeader.indexCount;

			// メッシュのインデックスフォーマットを設定する
			// インデックスのバイト数が2なら16ビット、4なら32ビット
			mesh.indexFormat = (meshHeader.indexSize == 2) ? DXGI_FORMAT_R16_UINT : DXGI_FORMAT_R32_UINT;

			// メッシュの頂点とインデックスの配列を確保する
			mesh.vertices.resize(meshHeader.vertexCount);
			mesh.indices.resize(meshHeader.indexCount * meshHeader.indexSize);

			// メッシュの頂点とインデックスの配列を読み込む
			file.read(reinterpret_cast<char*>(mesh.vertices.data()), mesh.vertices.size() * sizeof(ModelVertex));
			file.read(reinterpret_cast<char*>(mesh.indices.data()), mesh.indices.size());

			// 骨のあるモデルだけ、頂点ごとの骨の番号と重みを読み込む
			if (header.boneCount > 0) {
				mesh.skinVertices.resize(meshHeader.vertexCount);
				file.read(reinterpret_cast<char*>(mesh.skinVertices.data()), mesh.skinVertices.size() * sizeof(SkinVertex));
			}
		}
		// read()で頼まれたバイト数を読み切れなかったときに印(failbit)が立ち、fail()がtrueを返す。
		if (file.fail()) { core::Fatal(L"モデルのファイルが途中で終わっています。"); }
	}
} // namespace fangEngine::resource
