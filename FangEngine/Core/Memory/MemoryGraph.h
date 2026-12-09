/**
 * @file MemoryGraph.h
 * @brief メモリの横棒に描く量をまとめる処理
 */
#pragma once
#include <cstddef>
#include <vector>
#include "Memory.h"
#include "MemoryCounter.h"
#include "ProcessMemory.h"
#include "VideoMemory.h"


namespace fangEngine::core
{
	/**
	 * @brief 横棒に描く量
	 */
	struct MemoryGraph
	{
		size_t cpuSizes[enMemoryCategory_Num] = {};
		size_t gpuSizes[enMemoryCategory_Num] = {};
		size_t gpuTotalSize  = 0;
		size_t untrackedSize = 0; // OSの使用量のうち、札を付けていない残り
		size_t usedSize      = 0; // OSに聞いた使用量
		size_t limitSize     = 0; // OSに聞いた上限

		size_t gpuUntrackedSize = 0; // GPUの使用量のうち、数えていない残り
		size_t gpuUsedSize      = 0; // DXGIに聞いた使用量
		size_t gpuLimitSize     = 0; // DXGIに聞いた予算
	};


	/**
	 * @brief 札ごとにまとめたブロックの数と量
	 */
	struct TagSummary
	{
		const char* tag   = nullptr;
		size_t      count = 0;
		size_t      size  = 0;
	};


	/**
	 * @brief OSに聞いた量と、CPUとGPUで数えた量から、横棒に描く量を出す
	 * @details 残りはOSの使用量からCPUで数えた量だけを引く。
	 * GPUの物がOSの使用量に入るかは、PCのGPUとXboxで違うため引かない。
	 * GPUの残りは、DXGIの使用量からGPUで数えた量を引く。
	 */
	MemoryGraph BuildMemoryGraph(const ProcessMemory& processMemory, const VideoMemory& videoMemory, const MemoryCounter& cpuCounter, const MemoryCounter& gpuCounter);

	/** @brief 全体に対する割合を0から1で返す。全体が0なら0 */
	float GetRatio(size_t size, size_t wholeSize);

	/**
	 * @brief 残っているブロックを札ごとにまとめる
	 * @details 同じ文字列でも別の.cppに書くと番地が変わるため、文字列で比べる。
	 */
	std::vector<TagSummary> SummarizeByTag(const std::vector<Memory::BlockInformation>& blocks);
} // namespace fangEngine::core
