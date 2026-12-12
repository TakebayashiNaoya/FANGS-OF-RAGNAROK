/**
 * @file IResourceFinder.h
 * @brief 先に読んだ物をパスで引く口
 */
#pragma once
#include <filesystem>
#include <string>
#include "IResource.h"
#include "Log.h"


namespace fangEngine::core
{
	/**
	 * @brief Getが返す受け取り口
	 * @details 受け取る側の型（const Model&など）に変わるときに中身の型を確かめ、違えば止める。
	 * autoで受けると受け取り口のままになるため、型を書いて受ける。
	 */
	class ResourceReference
	{
	public:
		ResourceReference(const IResource& resource, const std::wstring& key) : m_resource(resource), m_key(key) {}

		template <typename T>
		operator const T&() const
		{
			const T* resource = dynamic_cast<const T*>(&m_resource);
			if (resource == nullptr) {
				Fatal((L"型の違うリソースとして引きました: " + m_key).c_str());
			}
			return *resource;
		}


	private:
		const IResource&    m_resource;
		const std::wstring& m_key; // 表の鍵。表が残っている間は消えない
	};


	/**
	 * @brief 先に読んだ物をパスで引く口
	 * @details 読む途中の物には引くことだけをさせるため、ResourceManagerをそのまま渡さずにこの口で渡す。
	 */
	class IResourceFinder
	{
	public:
		/** @brief 読んである物をパスで引く。読んでいなければ止める */
		virtual ResourceReference Get(const std::filesystem::path& path) const = 0;


	protected:
		~IResourceFinder() = default;
	};
} // namespace fangEngine::core
