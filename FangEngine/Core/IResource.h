/**
 * @file IResource.h
 * @brief ファイルから読む物の基底クラス
 */
#pragma once
#include <filesystem>


namespace fangEngine::core
{
	class IResourceFinder;


	/**
	 * @brief ファイルから読む物の基底クラス
	 * @details 読み方はその種類のクラスが一番よく知っているため、派生先でLoadを書く。
	 * RenderやAnimationの物も継ぐため、一番下のCoreに置く。
	 */
	class IResource
	{
	public:
		virtual ~IResource() = default;

		/**
		 * @brief ファイルを読む。読めなければ止める
		 * @param finder 先に読んだ物をパスで引く口
		 */
		virtual void Load(const std::filesystem::path& path, const IResourceFinder& finder) = 0;
	};
} // namespace fangEngine::core
