/**
 * @file Memory.h
 * @brief メモリ管理クラス
 */
#pragma once
#include <cstddef>
#include <vector>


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
		/** @brief メモリを確保する */
		void* MallocMemory(size_t size, const char* tag);

		/** @brief メモリを解放する */
		void FreeMemory(void* data);

		std::vector<BlockInformation> GetRemainingBlocks() const;
		inline size_t GetTotalMemorySize() const { return m_size; }
		inline size_t GetMemoryCount() const { return m_count; }


	private:
		struct Header;
#ifdef FANG_DEBUG_OR_PROFILE
		Header* m_head = nullptr; // 最後に確保したメモリブロックの先頭
#endif // FANG_DEBUG_OR_PROFILE


	private:
		size_t m_size  = 0; // 合計メモリサイズ
		size_t m_count = 0; // 確保したメモリの数
	};
} // namespace fangEngine::core
