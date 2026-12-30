/**
 * @file MemoryObject.h
 * @brief Memoryから作るオブジェクトの基底クラス
 */
#pragma once
#include <cstddef>
#include <new>

#include "Memory.h"


namespace fangEngine::core
{
	/**
	 * @brief Memoryから作るオブジェクトの基底クラス
	 * new (memory, 種類, タグ) T で作り、deleteすると確保したMemoryへ返す。
	 * 種類とタグを渡し忘れないように、new Tとstd::make_unique<T>はコンパイルエラーにする。
	 */
	class MemoryObject
	{
	public:
		// 取れなければnullptrを返し、コンストラクタは呼ばれない
		static void* operator new(size_t size, Memory& memory, EnMemoryCategory category, const char* tag) noexcept
		{
			return memory.MallocMemory(size, category, tag);
		}
		// Memoryは16バイト境界までしかそろえないため、それより大きい境界の型は作らせない
		static void* operator new(size_t size, std::align_val_t alignment, Memory& memory, EnMemoryCategory category, const char* tag) noexcept = delete;

		static void operator delete(void* data) { Memory::FreeMemory(data); }
		// コンストラクタが例外を投げたときだけ呼ばれる
		static void operator delete(void* data, Memory&, EnMemoryCategory, const char*) { Memory::FreeMemory(data); }


	protected:
		// 基底のポインタからdeleteさせない
		MemoryObject() = default;
		~MemoryObject() = default;
	};
} // namespace fangEngine::core
