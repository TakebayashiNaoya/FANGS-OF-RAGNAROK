/**
 * @file ProcessMemory.h
 * @brief OSに聞くメモリの使用量
 */
#pragma once
#include <cstddef>


namespace fangEngine::core
{
	/** @brief プロセスのメモリの使用量と上限 */
	struct ProcessMemory
	{
		size_t usedSize  = 0; // 確保した量(コミット)
		size_t limitSize = 0; // 確保できる量の上限
	};


	/** @brief OSにメモリの使用量と上限を聞く */
	ProcessMemory QueryProcessMemory();
} // namespace fangEngine::core
