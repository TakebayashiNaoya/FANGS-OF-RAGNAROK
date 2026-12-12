/**
 * @file ResourceManager.cpp
 * @brief ファイルから読んだ物を持ち、パスで引くクラスの実装
 */
#include "ResourceManager.h"
#include <string_view>
#include <system_error>
#include <vector>
#include "Core/Log.h"
#include "Resource/Animation/AnimationClip.h"
#include "Resource/Animation/AnimationSet.h"
#include "Resource/Animation/Skeleton.h"
#include "Resource/Model/Model.h"


namespace fangEngine::resource
{
	namespace
	{
		// 「Assets/Models」と「Assets\Models」を同じキーにする
		std::wstring ToKey(const std::filesystem::path& path)
		{
			return path.lexically_normal().make_preferred().native();
		}


		// 「.animset.json」のように点が2つある拡張子は、extension()では最後の「.json」しか取れないため、名前の末尾で見る
		bool EndsWith(const std::filesystem::path& path, std::wstring_view suffix)
		{
			const std::wstring& name = path.native();
			return name.size() >= suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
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
			{ L".fmodel", 0, [](core::Memory& memory, render::RenderContext& renderContext) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Asset, "Model") Model(memory, renderContext);
			} },
			{ L".skeleton", 0, [](core::Memory& memory, render::RenderContext&) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Animation, "Skeleton") Skeleton(memory);
			} },
			{ L".anim", 0, [](core::Memory& memory, render::RenderContext&) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Animation, "AnimationClip") AnimationClip(memory);
			} },
			// 骨格とクリップをパスで引くため、ほかを全部読んだあとに読む
			{ L".animset.json", 1, [](core::Memory& memory, render::RenderContext&) -> core::IResource* {
				return new (memory, core::enMemoryCategory_Animation, "AnimationSet") AnimationSet(memory);
			} },
		};
		constexpr int PASS_COUNT = 2;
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
		// どの種類にも当たらないファイル（.anim.jsonや.motionなど）は、読む物が自分で読むか、使わない物のため飛ばす。
		for (int pass = 0; pass < PASS_COUNT; ++pass) {
			for (const std::filesystem::path& path : paths) {
				for (const ResourceType& type : RESOURCE_TYPES) {
					if (type.pass != pass || EndsWith(path, type.extension) == false) continue;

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
