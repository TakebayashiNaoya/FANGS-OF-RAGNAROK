/**
 * @file ResourceManager.h
 * @brief ファイルから読んだ物を持ち、同じパスなら使い回すクラス
 */
#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"


namespace fangEngine::render
{
	class Model;
	class RenderContext;
}


namespace fangEngine::animation
{
	class AnimationClip;
	class AnimationSet;
	class Skeleton;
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

		/**
		 * @brief フォルダの下にある物を全部読む
		 * @details アニメーションセットは骨格とクリップをパスで引くため、ほかを全部読んでから読む。
		 */
		void LoadAll(const std::filesystem::path& folder);

		/** @brief 読んであるモデルを返す */
		const render::Model& GetModel(const std::filesystem::path& path) const;
		const animation::Skeleton& GetSkeleton(const std::filesystem::path& path) const;
		const animation::AnimationClip& GetAnimationClip(const std::filesystem::path& path) const;
		const animation::AnimationSet& GetAnimationSet(const std::filesystem::path& path) const;


	private:
		/** @brief モデルを1つ読み、表に入れる */
		void LoadModel(const std::filesystem::path& path);

		/** @brief .animset.jsonを1つ読み、骨格とクリップを表から引いて表に入れる */
		void LoadAnimationSet(const std::filesystem::path& path);


	private:
		render::RenderContext& m_renderContext;
		core::Memory&          m_memory;

		// キーはどれもパスの文字列
		core::UnorderedMap<std::wstring, std::unique_ptr<render::Model>>            m_models;
		core::UnorderedMap<std::wstring, std::unique_ptr<animation::Skeleton>>      m_skeletons;
		core::UnorderedMap<std::wstring, std::unique_ptr<animation::AnimationClip>> m_animationClips;
		// アニメーションセットは骨格とクリップを指すため、先に壊れるように下に置く
		core::UnorderedMap<std::wstring, std::unique_ptr<animation::AnimationSet>>  m_animationSets;
	};
} // namespace fangEngine::resource
