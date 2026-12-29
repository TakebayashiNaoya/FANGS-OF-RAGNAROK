/**
 * @file MemoryCounter.cpp
 * @brief 種類ごとのメモリの量を数えるクラスの実装
 */
#include "MemoryCounter.h"

#include <cassert>


namespace fangEngine::core
{
	void MemoryCounter::Add(EnMemoryCategory category, size_t size)
	{
		m_sizes[category] += size;
	}


	void MemoryCounter::Subtract(EnMemoryCategory category, size_t size)
	{
		assert(m_sizes[category] >= size);
		m_sizes[category] -= size;
	}


	size_t MemoryCounter::GetTotalSize() const
	{
		size_t totalSize = 0;
		for (size_t size : m_sizes) {
			totalSize += size;
		}
		return totalSize;
	}
} // namespace fangEngine::core
