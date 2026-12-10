/**
 * @file VideoMemory.h
 * @brief GPUに聞くメモリの使用量
 */
#pragma once
#include <cstddef>


namespace fangEngine::core
{
	/** @brief GPUのメモリの使用量と、OSがこのプロセスに許す予算 */
	struct VideoMemory
	{
		size_t usedSize  = 0; // 使っている量
		size_t limitSize = 0; // 予算
	};
} // namespace fangEngine::core
