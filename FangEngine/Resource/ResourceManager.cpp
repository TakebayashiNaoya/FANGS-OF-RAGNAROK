/**
 * @file ResourceManager.cpp
 * @brief 種類ごとのバンクを並べて持ち、ファイルを読ませるクラスの実装
 */
#include "ResourceManager.h"

#include <cwchar>
#include <system_error>
#include <vector>


namespace fangEngine::resource
{
	namespace
	{
		// ファイル名の最初の点から後ろ全部を拡張子とみなす（Wolf.animset.jsonなら.animset.json）
		// extension()は最後の「.json」しか返さないため。
		std::wstring GetExtension(const std::filesystem::path& path)
		{
			const std::wstring name = path.filename().native();
			const size_t dot = name.find(L'.');
			return dot == std::wstring::npos ? std::wstring() : name.substr(dot);
		}
	} // namespace


	ResourceManager::ResourceManager(render::RenderContext& renderContext, core::Memory& memory)
		: m_memory(memory)
		, m_textureBank(memory, renderContext)
		, m_modelBank(memory, renderContext, m_textureBank)
		, m_skeletonBank(memory)
		, m_animationClipBank(memory)
		, m_animationSetBank(memory, m_skeletonBank, m_animationClipBank)
		, m_uiLayoutBank(memory, m_textureBank)
		, m_gameBanks(memory, core::enMemoryCategory_Asset, "ResourceManager")
	{
	}


	// std::vectorは要素を壊す順を決めていないため、後ろから1つずつ壊す。メンバのバンクはこのあと宣言の逆の順に壊れる
	ResourceManager::~ResourceManager()
	{
		while (m_gameBanks.empty() == false) {
			m_gameBanks.pop_back();
		}
	}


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

		// エンジンのバンク ➡ ゲームのバンクの順に回し、拡張子の合うファイルを全部読ませる
		// どのバンクにも当たらないファイル（クリップの.jsonや.motionなど）は、読む物が自分で読むか、使わない物のため飛ばす。
		const auto loadMatchingFiles = [&paths](IResourceBank& bank) {
			for (const std::filesystem::path& path : paths) {
				if (GetExtension(path) == bank.GetExtension()) {
					bank.Load(path);
				}
			}
		};
		for (IResourceBank* bank : GetEngineBanks()) {
			loadMatchingFiles(*bank);
		}
		for (const std::unique_ptr<IResourceBank>& bank : m_gameBanks) {
			loadMatchingFiles(*bank);
		}
	}


	std::array<IResourceBank*, 6> ResourceManager::GetEngineBanks()
	{
		return { &m_textureBank, &m_modelBank, &m_skeletonBank, &m_animationClipBank, &m_animationSetBank, &m_uiLayoutBank };
	}


	void ResourceManager::CheckExtension(const IResourceBank& bank)
	{
		const auto fatalIfSame = [&bank](const IResourceBank& added) {
			if (std::wcscmp(added.GetExtension(), bank.GetExtension()) == 0) {
				core::Fatal((L"同じ拡張子のバンクを2回足しています: " + std::wstring(bank.GetExtension())).c_str());
			}
		};
		for (IResourceBank* added : GetEngineBanks()) {
			fatalIfSame(*added);
		}
		for (const std::unique_ptr<IResourceBank>& added : m_gameBanks) {
			fatalIfSame(*added);
		}
	}
} // namespace fangEngine::resource
