/**
 * @file Memory.h
 * @brief メモリ管理クラス
 */
#pragma once
#include <cstddef>
#include <vector>
#include "MemoryCounter.h"


namespace fangEngine::core
{
	/**
	 * @brief メモリ管理クラス
	 * 解放し忘れが見えなくなるため、破棄しても残ったブロックは解放しない
	 */
	class Memory
	{
	public:
		struct BlockInformation
		{
			const void* data; // 呼ぶ側へ返したアドレス
			size_t      size;
			const char* tag;
		};


	public:
		/**
		 * @brief メモリを確保する
		 * @param category 量を数える種類
		 * @param tag 誰が取ったかを一覧で見るためのタグ
		 */
		void* MallocMemory(size_t size, EnMemoryCategory category, const char* tag);

		/** @brief メモリを解放する。確保したMemoryへ返す */
		static void FreeMemory(void* data);

		std::vector<BlockInformation> GetRemainingBlocks() const;
		inline size_t GetTotalMemorySize() const { return m_counter.GetTotalSize(); }
		inline size_t GetMemoryCount() const { return m_count; }

		/** @brief 残っているブロックのヘッダーの合計。数えた量には入らない */
		size_t GetOverheadSize() const;

		inline const MemoryCounter& GetCounter() const { return m_counter; }


	private:
		struct Header;
#ifdef FANG_DEBUG_OR_PROFILE
		Header* m_head = nullptr; // 最後に確保したメモリブロックの先頭
#endif // FANG_DEBUG_OR_PROFILE


	private:
		MemoryCounter m_counter;   // 種類ごとの確保した量
		size_t        m_count = 0; // 確保したメモリの数
	};
} // namespace fangEngine::core
