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
	 * @details 読み込みは呼んだスレッドで終わるまで待つ。
	 *          GPUの物を持つため、RenderContextより先にFinalizeで捨てる。
	 */
	class ResourceManager : private core::Noncopyable
	{
	public:
		static ResourceManager& GetInstance();

		void Initialize(render::RenderContext& renderContext) { m_renderContext = &renderContext; }

		/**
		 * @brief 持っている物を全部捨てる
		 * @details GPUが読み終えてから呼ぶ。
		 */
		void Finalize();

		/**
		 * @brief モデルを読む。同じパスを読んだことがあれば、そのモデルを返す
		 * @param path 作業フォルダから見たパス
		 * @return 読めなかったらnullptr
		 */
		const render::Model* LoadModel(const std::filesystem::path& path);


	private:
		ResourceManager() = default;
		~ResourceManager();


	private:
		render::RenderContext* m_renderContext = nullptr;

		std::unordered_map<std::wstring, std::unique_ptr<render::Model>> m_models; // キーはパスの文字列
	};
} // namespace fangEngine::resource
