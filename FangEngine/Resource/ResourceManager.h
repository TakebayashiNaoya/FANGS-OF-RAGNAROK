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
		void Initialize(render::RenderContext& renderContext) { m_renderContext = &renderContext; }
		/**
		 * @brief 持っている物を全部捨てる
		 * GPUが読み終えてから、RenderContextより先に呼ぶ
		 */
		void Finalize();

		/** @brief 同じパスなら前に読んだモデルを返す */
		const render::Model* LoadModel(const std::filesystem::path& path);

		static ResourceManager& GetInstance();


	private:
		ResourceManager() = default;
		~ResourceManager();


	private:
		render::RenderContext* m_renderContext = nullptr;

		std::unordered_map<std::wstring, std::unique_ptr<render::Model>> m_models; // キーはパスの文字列
	};
} // namespace fangEngine::resource
