/**
 * @file RuntimeHeap.h
 * @brief Cランタイムのヒープに聞く量
 */
#pragma once
#include <cstddef>


namespace fangEngine::core
{
	/**
	 * @brief Cランタイムのヒープに残っているブロックの合計を聞く
	 * @details exeの中のmallocとnewで取った量が入り、DLLが取った量は入らない。
	 * 聞けるのはDebugだけで、ほかの構成では0を返す。
	 */
	size_t QueryRuntimeHeapSize();
} // namespace fangEngine::core
