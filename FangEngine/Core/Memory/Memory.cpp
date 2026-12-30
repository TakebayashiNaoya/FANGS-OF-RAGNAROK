/**
 * @file Memory.cpp
 * @brief メモリ管理クラスの実装
 */
#include "Memory.h"

#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <cstring>


namespace fangEngine::core
{
	namespace
	{
#ifdef FANG_DEBUG_OR_PROFILE
		constexpr size_t HEADER_SIZE = 48;
#else
		constexpr size_t HEADER_SIZE = 32;
#endif // FANG_DEBUG_OR_PROFILE
	}


	struct Memory::Header
	{
		size_t           size;     // メモリブロックのサイズ
		EnMemoryCategory category; // 返すときに同じ種類から引くため、Releaseでも持つ
		Memory*          owner;    // 返すときに、確保したMemoryから引くため

#ifdef FANG_DEBUG_OR_PROFILE
		// A→B→C順に確保した場合、BのnextはA、previousはCを指す
		Header* next;     // 一つ前に確保したメモリブロックへのポインタ
		Header* previous; // 次に確保したメモリブロックへのポインタ

		const char* tag;  // メモリブロックのタグ
#endif // FANG_DEBUG_OR_PROFILE
	};


	size_t Memory::GetTotalMemorySize() const
	{
		std::lock_guard lock(m_mutex);
		return m_counter.GetTotalSize();
	}


	size_t Memory::GetMemoryCount() const
	{
		std::lock_guard lock(m_mutex);
		return m_count;
	}


	size_t Memory::GetOverheadSize() const
	{
		std::lock_guard lock(m_mutex);
		return m_count * HEADER_SIZE;
	}


	MemoryCounter Memory::GetCounter() const
	{
		std::lock_guard lock(m_mutex);
		return m_counter;
	}


	std::vector<Memory::BlockInformation> Memory::GetRemainingBlocks() const
	{
		std::vector<BlockInformation> blocks;

#ifdef FANG_DEBUG_OR_PROFILE
		std::lock_guard lock(m_mutex);
		Header* current = m_head;
		while (current != nullptr) {
			const void* block = current;
			const void* data = static_cast<const std::byte*>(block) + HEADER_SIZE;
			blocks.push_back({ data, current->size, current->tag });
			current = current->next;
		}
#endif // FANG_DEBUG_OR_PROFILE

		return blocks;
	}



	void* Memory::MallocMemory(size_t size, EnMemoryCategory category, const char* tag)
	{
		// Joltは16バイト境界の番地を求めるため、ヘッダーの後ろも16バイト境界にそろえる
		static_assert(sizeof(Header) <= HEADER_SIZE);
		static_assert(HEADER_SIZE % 16 == 0);

		// ヘッダーを含めた合計サイズがsize_t型の最大値を超える場合nullptrを返す
		if (size > SIZE_MAX - HEADER_SIZE) return nullptr;

		// メモリを確保する際に、ヘッダーサイズ分の余裕を持たせる
		void* block = std::malloc(size + HEADER_SIZE);

		if (block == nullptr) return nullptr;

		// ヘッダーにサイズ情報を格納する
		Header* header = static_cast<Header*>(block);
		header->size     = size;
		header->category = category;
		header->owner    = this;
		// ヘッダーの後ろのメモリ領域を返す
		void* data = static_cast<std::byte*>(block) + HEADER_SIZE;

		// mallocとfreeは鍵の外で呼ぶ。
		// ほかのスレッドを待たせる時間を短くするため
		std::lock_guard lock(m_mutex);
		// 種類ごとの量を更新する
		m_counter.Add(category, size);
		// 確保したメモリの数を更新する
		m_count++;

#ifdef FANG_DEBUG_OR_PROFILE
		// メモリブロックのタグを格納する
		header->tag = tag;

		// 一番最初のメモリブロックの場合、m_headはnullptrなので、if文でチェックする
		// 今のメモリブロックのpreviousは、新しく確保したメモリブロックを指す
		if (m_head != nullptr) {
			m_head->previous = header;
		}
		// 今のメモリブロックを新しく確保したメモリブロックのnextに設定する
		header->next = m_head;
		// 新しく確保したメモリブロックをm_headに設定する
		m_head = header;
		// 新しく確保したメモリブロックのpreviousはnullptrにしておく
		m_head->previous = nullptr;
#endif // FANG_DEBUG_OR_PROFILE

		return data;
	}


	void* Memory::ReallocMemory(void* data, size_t size, EnMemoryCategory category, const char* tag)
	{
		if (data == nullptr) return MallocMemory(size, category, tag);

		void* newData = MallocMemory(size, category, tag);
		if (newData == nullptr) return nullptr;

		void* block = static_cast<std::byte*>(data) - HEADER_SIZE;
		const size_t oldSize = static_cast<Header*>(block)->size;
		std::memcpy(newData, data, std::min(oldSize, size));
		FreeMemory(data);
		return newData;
	}


	void Memory::FreeMemory(void* data)
	{
		if (data == nullptr)	return;

		// ヘッダーの前のメモリ領域を取得する
		void* block = static_cast<std::byte*>(data) - HEADER_SIZE;
		// ヘッダーに格納されたサイズ情報を取得する
		Header* header = static_cast<Header*>(block);
		Memory& owner = *header->owner;
		{
			std::lock_guard lock(owner.m_mutex);
			// 種類ごとの量を更新する
			owner.m_counter.Subtract(header->category, header->size);
			// 確保したメモリの数を更新する
			owner.m_count--;

#ifdef FANG_DEBUG_OR_PROFILE
			// メモリブロックの前後のリンクを更新する
			if (header->next != nullptr) {
				header->next->previous = header->previous;
			}
			if (header->previous != nullptr) {
				header->previous->next = header->next;
			}
			// 今解放しようとしているメモリブロックの先頭がm_headである場合、m_headを一つ前に更新する
			if (owner.m_head == header) {
				owner.m_head = header->next;
			}
#endif // FANG_DEBUG_OR_PROFILE
		}

		// メモリを解放する
		std::free(block);
	}
} // namespace fangEngine::core
