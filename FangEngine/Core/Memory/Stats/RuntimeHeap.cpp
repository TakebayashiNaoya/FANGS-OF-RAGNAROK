/**
 * @file RuntimeHeap.cpp
 * @brief Cランタイムのヒープに聞く処理の実装
 */
#include "RuntimeHeap.h"

#include <crtdbg.h>


namespace fangEngine::core
{
	size_t QueryRuntimeHeapSize()
	{
#ifdef _DEBUG
		// 全部のブロックを歩くため、毎フレームは呼ばない
		_CrtMemState state{};
		_CrtMemCheckpoint(&state);
		return state.lSizes[_NORMAL_BLOCK];
#else
		return 0;
#endif // _DEBUG
	}
} // namespace fangEngine::core
