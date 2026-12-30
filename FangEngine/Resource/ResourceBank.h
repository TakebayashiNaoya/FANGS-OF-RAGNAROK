/**
 * @file ResourceBank.h
 * @brief 1種類の物を読んで持ち、パスで引くバンク
 */
#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include <utility>

#include "Core/Log.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"


namespace fangEngine::resource
{
	/**
	 * @brief ResourceManagerが中身の型を知らずに並べるバンクの口
	 */
	class IResourceBank : public core::MemoryObject, private core::Noncopyable
	{
	public:
		virtual ~IResourceBank() = default;

		/** @brief 読むファイルの拡張子。ファイル名の最初の点から後ろ全部（.animset.jsonなど） */
		virtual const wchar_t* GetExtension() const = 0;

		/** @brief ファイルを1つ読み、使う形にして持つ。読めなければ止める */
		virtual void Load(const std::filesystem::path& path) = 0;


	protected:
		/** @brief 「Assets/Models」と「Assets\Models」を同じキーにする */
		static std::wstring ToKey(const std::filesystem::path& path) { return path.lexically_normal().make_preferred().native(); }
	};


	/**
	 * @brief パスからTへの表を持つバンク。種類ごとのバンクはこれを継ぎ、拡張子とLoadだけを書く
	 */
	template <typename T>
	class ResourceBank : public IResourceBank
	{
	public:
		/** @brief 読んである物をパスで引く。読んでいなければ止める */
		const T& Find(const std::filesystem::path& path) const;


	protected:
		explicit ResourceBank(core::Memory& memory) : m_memory(memory), m_resources(memory, core::enMemoryCategory_Asset, "ResourceBank") {}

		/** @brief 読み終えた物をパスで引けるようにする */
		void Register(const std::filesystem::path& path, std::unique_ptr<T> resource) { m_resources.emplace(ToKey(path), std::move(resource)); }

		core::Memory& GetMemory() const { return m_memory; }


	private:
		core::Memory&                                        m_memory;
		core::UnorderedMap<std::wstring, std::unique_ptr<T>> m_resources; // キーはToKeyでそろえたパス
	};


	template <typename T>
	const T& ResourceBank<T>::Find(const std::filesystem::path& path) const
	{
		const auto found = m_resources.find(ToKey(path));
		if (found == m_resources.end()) {
			core::Fatal((L"読んでいないリソースです: " + path.native()).c_str());
		}
		return *found->second;
	}
} // namespace fangEngine::resource
