/**
 * @file ResourceManager.h
 * @brief ファイルから読んだ物を持ち、パスで引くクラス
 */
#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include "Core/IResource.h"
#include "Core/IResourceFinder.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"


namespace fangEngine::render
{
	class RenderContext;
}


namespace fangEngine::resource
{
	/**
	 * @brief ファイルから読んだ物を持ち、パスで引くクラス
	 */
	class ResourceManager : public core::IResourceFinder, private core::Noncopyable
	{
	public:
		ResourceManager(render::RenderContext& renderContext, core::Memory& memory);
		~ResourceManager();

		/**
		 * @brief フォルダの下にある物を、拡張子で種類を決めて全部読む
		 * @details アニメーションセットとレイアウトはほかの物をパスで引くため、ほかを全部読んでから読む。
		 */
		void LoadAll(const std::filesystem::path& folder);

		/** @brief 読んである物をパスで引く。読んでいなければ止める */
		core::ResourceReference Get(const std::filesystem::path& path) const override;


	private:
		render::RenderContext& m_renderContext;
		core::Memory&          m_memory;

		core::UnorderedMap<std::wstring, std::unique_ptr<core::IResource>> m_resources; // キーはパスの文字列
	};
} // namespace fangEngine::resource
