/**
 * @file ResourceManager.cpp
 * @brief ファイルから読んだ物を持ち、パスで引くクラスの実装
 */
#include "ResourceManager.h"
#include <system_error>
#include <vector>
#include "Core/Log.h"
#include "Resource/Animation/AnimationClip.h"
#include "Resource/Animation/AnimationSet.h"
#include "Resource/Animation/Skeleton.h"
#include "Resource/Model/Model.h"
#include "Resource/Texture/Texture.h"
#include "Resource/UI/UILayout.h"


namespace fangEngine::resource
{
	namespace
	{
		// 「Assets/Models」と「Assets\Models」を同じキーにする
		std::wstring ToKey(const std::filesystem::path& path)
		{
			return path.lexically_normal().make_preferred().native();
		}


		// ファイル名の最初の点から後ろ全部を拡張子とみなす（Wolf.animset.jsonなら.animset.json）
		// extension()は最後の「.json」しか返さないため。
		std::wstring GetExtension(const std::filesystem::path& path)
		{
			const std::wstring name = path.filename().native();
			const size_t dot = name.find(L'.');
			return dot == std::wstring::npos ? std::wstring() : name.substr(dot);
		}


		// 読む物の種類
		// 種類を足すときは、そのクラスにLoadを書き、ここに1行足す。
		struct ResourceType
		{
			const wchar_t* extension;
			int            pass;                                                                   // 何回目に読むか
			core::IResource* (*create)(core::Memory& memory, render::RenderContext& renderContext); // 種類ごとに要る物を渡して作る
		};

		constexpr ResourceType RESOURCE_TYPES[] = {
			{ L".dds", 0, [](core::Memory& memory, render::RenderContext& renderContext) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Asset, "Texture") Texture(memory, renderContext);
			} },
			// テクスチャをパスで引くため、テクスチャのあとに読む
			{ L".fmodel", 1, [](core::Memory& memory, render::RenderContext& renderContext) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Asset, "Model") Model(memory, renderContext);
			} },
			{ L".skeleton", 1, [](core::Memory& memory, render::RenderContext&) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Animation, "Skeleton") Skeleton(memory);
			} },
			{ L".anim", 1, [](core::Memory& memory, render::RenderContext&) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Animation, "AnimationClip") AnimationClip(memory);
			} },
			// 骨格とクリップをパスで引くため、ほかを全部読んだあとに読む
			{ L".animset.json", 2, [](core::Memory& memory, render::RenderContext&) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Animation, "AnimationSet") AnimationSet(memory);
			} },
			// テクスチャなどほかの物をパスで引くため、ほかを全部読んだあとに読む
			{ L".layout.json", 2, [](core::Memory& memory, render::RenderContext&) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Asset, "UILayout") UILayout(memory);
			} },
		};
		constexpr int PASS_COUNT = 3;
	} // namespace


	ResourceManager::ResourceManager(render::RenderContext& renderContext, core::Memory& memory)
		: m_renderContext(renderContext)
		, m_memory(memory)
		, m_resources(memory, core::enMemoryCategory_Asset, "ResourceManager")
	{
	}


	// 表が1つのため、アニメーションセットより先に骨格やクリップが壊れることがある。
	// アニメーションセットは壊れるときに骨格もクリップもさわらないため、順番は問わない。
	ResourceManager::~ResourceManager() = default;


	void ResourceManager::LoadAll(const std::filesystem::path& folder)
	{
		// フォルダの下のファイルを集める
		std::error_code errorCode;
		std::filesystem::recursive_directory_iterator files(folder, errorCode);
		if (errorCode) {
			core::Fatal((L"アセットのフォルダを読めませんでした: " + folder.native()).c_str());
		}
		std::vector<std::filesystem::path> paths;
		for (const std::filesystem::directory_entry& entry : files) {
			paths.push_back(entry.path());
		}

		// 種類の表の回の順に読む
		// どの種類にも当たらないファイル（クリップの.jsonや.motionなど）は、読む物が自分で読むか、使わない物のため飛ばす。
		for (int pass = 0; pass < PASS_COUNT; ++pass) {
			for (const std::filesystem::path& path : paths) {
				const std::wstring extension = GetExtension(path);
				for (const ResourceType& type : RESOURCE_TYPES) {
					if (type.pass != pass || extension != type.extension) continue;

					std::unique_ptr<core::IResource> resource(type.create(m_memory, m_renderContext));
					resource->Load(path, *this);
					m_resources.emplace(ToKey(path), std::move(resource));
					break;
				}
			}
		}
	}


	core::ResourceReference ResourceManager::Get(const std::filesystem::path& path) const
	{
		const auto found = m_resources.find(ToKey(path));
		if (found == m_resources.end()) {
			core::Fatal((L"読んでいないリソースです: " + path.native()).c_str());
		}
		return core::ResourceReference(*found->second, found->first);
	}
} // namespace fangEngine::resource
