/**
 * @file Win32ProcessMemory.cpp
 * @brief Win32でメモリの使用量を聞く処理の実装
 */
#include "ProcessMemory.h"

#include <Windows.h>

// psapi.hはWindows.hの型を使うため、あとで読む。
#include <psapi.h>


namespace fangEngine::core
{
	ProcessMemory QueryProcessMemory()
	{
		PROCESS_MEMORY_COUNTERS_EX processCounters{};
		GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&processCounters), sizeof(processCounters));

		MEMORYSTATUSEX memoryStatus{};
		memoryStatus.dwLength = sizeof(memoryStatus);
		GlobalMemoryStatusEx(&memoryStatus);

		ProcessMemory processMemory;
		processMemory.usedSize  = processCounters.PrivateUsage;
		processMemory.limitSize = static_cast<size_t>(memoryStatus.ullTotalPageFile);
		return processMemory;
	}
} // namespace fangEngine::core
