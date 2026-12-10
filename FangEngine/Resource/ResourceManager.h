/**
 * @file ResourceManager.h
 * @brief ファイルから読んだ物を持ち、同じパスなら使い回すクラス
 */
#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	class Memory;
}


namespace fangEngine::render
{
	class Model;
	class RenderContext;
}


namespace fangEngine::resource
{
	/**
	 * @brief ファイルから読んだ物を持ち、同じパスなら使い回すクラス
	 */
	class ResourceManager : private core::Noncopyable
	{
	public:
		ResourceManager(render::RenderContext& renderContext, core::Memory& memory);
		~ResourceManager();

		/** @brief フォルダの下にあるモデルを全部読む */
		void LoadAll(const std::filesystem::path& folder);

		/** @brief 読んであるモデルを返す */
		const render::Model* GetModel(const std::filesystem::path& path) const;


	private:
		/** @brief モデルを1つ読み、表に入れる */
		void LoadModel(const std::filesystem::path& path);


	private:
		render::RenderContext& m_renderContext;
		core::Memory&          m_memory;

		std::unordered_map<std::wstring, std::unique_ptr<render::Model>> m_models; // キーはパスの文字列
	};
} // namespace fangEngine::resource
