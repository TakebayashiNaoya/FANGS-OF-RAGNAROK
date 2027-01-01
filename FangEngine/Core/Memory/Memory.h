/**
 * @file Memory.h
 * @brief メモリ管理クラス
 */
#pragma once
#include <cassert>
#include <cstddef>
#include <mutex>
#include <vector>

#include "Core/Noncopyable.h"
#include "MemoryCounter.h"


namespace fangEngine::core
{
	/**
	 * @brief メモリ管理クラス
	 * 解放し忘れが見えなくなるため、破棄しても残ったブロックは解放しない
	 * SDLは別のスレッドからも確保するため、数と一覧は鍵を取ってから書き換える
	 */
	class Memory : private Noncopyable
	{
	public:
		struct BlockInformation
		{
			const void* data; // 呼ぶ側へ返したアドレス
			size_t      size;
			const char* tag;
		};


	public:
		static void CreateInstance()
		{
			assert(s_instance == nullptr);
			s_instance = new Memory();
		}
		static Memory& GetInstance()
		{
			assert(s_instance != nullptr);
			return *s_instance;
		}
		static void DeleteInstance()
		{
			delete s_instance;
			s_instance = nullptr;
		}

		/**
		 * @brief メモリを確保する
		 * @param category 量を数える種類
		 * @param tag 誰が取ったかを一覧で見るためのタグ
		 */
		void* MallocMemory(size_t size, EnMemoryCategory category, const char* tag);

		/**
		 * @brief 大きさを変えて取り直す。中身は短いほうに合わせて写す
		 * @details 古い大きさはヘッダーから読む。失敗したらnullptrを返し、dataはそのまま残す
		 */
		void* ReallocMemory(void* data, size_t size, EnMemoryCategory category, const char* tag);

		/** @brief メモリを解放する。確保したMemoryへ返す */
		static void FreeMemory(void* data);

		std::vector<BlockInformation> GetRemainingBlocks() const;
		size_t GetTotalMemorySize() const;
		size_t GetMemoryCount() const;

		/** @brief 残っているブロックのヘッダーの合計。数えた量には入らない */
		size_t GetOverheadSize() const;

		/** @brief 返したあとに別のスレッドが書き換えても崩れないよう、写しを返す */
		MemoryCounter GetCounter() const;


	private:
		Memory() = default;
		~Memory() = default;


	private:
		static inline Memory* s_instance = nullptr;

		struct Header;
#ifdef FANG_DEBUG_OR_PROFILE
		Header* m_head = nullptr; // 最後に確保したメモリブロックの先頭
#endif // FANG_DEBUG_OR_PROFILE


	private:
		mutable std::mutex m_mutex;
		MemoryCounter      m_counter;   // 種類ごとの確保した量
		size_t             m_count = 0; // 確保したメモリの数
	};
} // namespace fangEngine::core
