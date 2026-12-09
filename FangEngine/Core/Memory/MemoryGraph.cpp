/**
 * @file MemoryGraph.cpp
 * @brief メモリの横棒に描く量をまとめる処理の実装
 */
#include "MemoryGraph.h"
#include <algorithm>
#include <cstring>


namespace fangEngine::core
{
	MemoryGraph BuildMemoryGraph(const ProcessMemory& processMemory, const VideoMemory& videoMemory, const MemoryCounter& cpuCounter, const MemoryCounter& gpuCounter)
	{
		MemoryGraph graph;
		for (int category = 0; category < enMemoryCategory_Num; category++) {
			graph.cpuSizes[category] = cpuCounter.GetSize(static_cast<EnMemoryCategory>(category));
			graph.gpuSizes[category] = gpuCounter.GetSize(static_cast<EnMemoryCategory>(category));
		}
		graph.gpuTotalSize = gpuCounter.GetTotalSize();
		graph.usedSize     = processMemory.usedSize;
		graph.limitSize    = processMemory.limitSize;
		graph.gpuUsedSize  = videoMemory.usedSize;
		graph.gpuLimitSize = videoMemory.limitSize;

		// 数えた量のほうが大きいときは、残りを0にする
		const size_t cpuTotalSize = cpuCounter.GetTotalSize();
		if (processMemory.usedSize > cpuTotalSize) {
			graph.untrackedSize = processMemory.usedSize - cpuTotalSize;
		}
		if (videoMemory.usedSize > graph.gpuTotalSize) {
			graph.gpuUntrackedSize = videoMemory.usedSize - graph.gpuTotalSize;
		}
		return graph;
	}


	float GetRatio(size_t size, size_t wholeSize)
	{
		if (wholeSize == 0) return 0.0f;

		const double ratio = static_cast<double>(size) / static_cast<double>(wholeSize);
		return static_cast<float>(std::min(ratio, 1.0));
	}


	std::vector<TagSummary> SummarizeByTag(const std::vector<Memory::BlockInformation>& blocks)
	{
		std::vector<TagSummary> summaries;
		for (const Memory::BlockInformation& block : blocks) {
			auto found = std::find_if(summaries.begin(), summaries.end(), [&block](const TagSummary& summary) {
				return std::strcmp(summary.tag, block.tag) == 0;
			});
			if (found == summaries.end()) {
				summaries.push_back({ block.tag, 0, 0 });
				found = summaries.end() - 1;
			}
			found->count++;
			found->size += block.size;
		}
		return summaries;
	}
} // namespace fangEngine::core
