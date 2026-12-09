/**
 * @file MemoryGraph.h
 * @brief メモリの横棒に描く量をまとめる処理
 */
#pragma once
#include <cstddef>
#include "MemoryCounter.h"
#include "ProcessMemory.h"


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
	};


	/**
	 * @brief OSに聞いた量と、CPUとGPUで数えた量から、横棒に描く量を出す
	 * @details 残りはOSの使用量からCPUで数えた量だけを引く。
	 * GPUの物がOSの使用量に入るかは、PCのGPUとXboxで違うため引かない。
	 */
	MemoryGraph BuildMemoryGraph(const ProcessMemory& processMemory, const MemoryCounter& cpuCounter, const MemoryCounter& gpuCounter);

	/** @brief 全体に対する割合を0から1で返す。全体が0なら0 */
	float GetRatio(size_t size, size_t wholeSize);
} // namespace fangEngine::core
