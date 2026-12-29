/**
 * @file StlAllocator.h
 * @brief 標準のコンテナの確保をMemoryに通すアロケーター
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <new>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Memory.h"


namespace fangEngine::core
{
	/**
	 * @brief 標準のコンテナの確保をMemoryに通すアロケーター
	 * 種類とタグを渡し忘れないように、既定のコンストラクタは作らない。
	 */
	template <typename T>
	class StlAllocator
	{
	public:
		using value_type = T;

		// 代入とswapで、中身と一緒に種類とタグも移す
		using propagate_on_container_copy_assignment = std::true_type;
		using propagate_on_container_move_assignment = std::true_type;
		using propagate_on_container_swap            = std::true_type;


	public:
		StlAllocator(Memory& memory, EnMemoryCategory category, const char* tag)
			: m_memory(&memory), m_category(category), m_tag(tag) {}

		// mapやデバッグ版のvectorは、要素とは別の型を同じ種類とタグで取るため
		template <typename U>
		StlAllocator(const StlAllocator<U>& other)
			: m_memory(other.m_memory), m_category(other.m_category), m_tag(other.m_tag) {}

		T* allocate(size_t count)
		{
			// Memoryは16バイト境界までしかそろえないため
			static_assert(alignof(T) <= 16, "16バイトを超える境界の型は入れられません");

			if (count > SIZE_MAX / sizeof(T)) throw std::bad_array_new_length();

			void* data = m_memory->MallocMemory(count * sizeof(T), m_category, m_tag);
			if (data == nullptr) throw std::bad_alloc();
			return static_cast<T*>(data);
		}

		void deallocate(T* data, size_t) { Memory::FreeMemory(data); }

		// FreeMemoryはヘッダーに書いた持ち主へ返すため、どのアロケーターで取った物でも返せる
		template <typename U>
		bool operator==(const StlAllocator<U>&) const { return true; }


	private:
		template <typename U> friend class StlAllocator;

		Memory*          m_memory;
		EnMemoryCategory m_category;
		const char*      m_tag;
	};




	/************************************/


	/**
	 * @brief Memoryから取るstd::vector
	 * 標準のコンテナはデストラクタが仮想でないため、std::vectorのポインタでdeleteしない。
	 */
	template <typename T>
	class Vector : public std::vector<T, StlAllocator<T>>
	{
		using Base = std::vector<T, StlAllocator<T>>;


	public:
		using Base::Base;
		using Base::operator=;

		Vector(Memory& memory, EnMemoryCategory category, const char* tag)
			: Base(StlAllocator<T>(memory, category, tag)) {}
	};




	/************************************/


	/**
	 * @brief Memoryから取るstd::map
	 */
	template <typename Key, typename Value, typename Compare = std::less<Key>>
	class Map : public std::map<Key, Value, Compare, StlAllocator<std::pair<const Key, Value>>>
	{
		using Base = std::map<Key, Value, Compare, StlAllocator<std::pair<const Key, Value>>>;


	public:
		using Base::Base;
		using Base::operator=;

		Map(Memory& memory, EnMemoryCategory category, const char* tag)
			: Base(typename Base::allocator_type(memory, category, tag)) {}
	};




	/************************************/


	/**
	 * @brief Memoryから取るstd::unordered_map
	 */
	template <typename Key, typename Value, typename Hash = std::hash<Key>, typename KeyEqual = std::equal_to<Key>>
	class UnorderedMap : public std::unordered_map<Key, Value, Hash, KeyEqual, StlAllocator<std::pair<const Key, Value>>>
	{
		using Base = std::unordered_map<Key, Value, Hash, KeyEqual, StlAllocator<std::pair<const Key, Value>>>;


	public:
		using Base::Base;
		using Base::operator=;

		UnorderedMap(Memory& memory, EnMemoryCategory category, const char* tag)
			: Base(typename Base::allocator_type(memory, category, tag)) {}
	};
} // namespace fangEngine::core
