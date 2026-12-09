/**
 * @file GpuMemory.h
 * @brief GPUの物の大きさをGPUに聞く関数
 */
#pragma once
#include <d3d12.h>
#include <cstddef>


namespace fangEngine::render
{
	/**
	 * @brief GPUの物がGPUのメモリをどれだけ取っているかを聞く
	 * @details バッファは64KiB単位に切り上がり、テクスチャは置き方で変わるため、作った物の設定をGPUに渡して聞く。
	 * nullptrと、聞けなかったときは0を返す。
	 */
	size_t QueryGpuMemorySize(ID3D12Resource* resource);
} // namespace fangEngine::render
