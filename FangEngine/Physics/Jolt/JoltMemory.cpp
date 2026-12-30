/**
 * @file JoltMemory.cpp
 * @brief Joltの確保をcore::Memoryに通す関数の実装
 */
#include "JoltMemory.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>

#include <Jolt/Jolt.h>
#include <Jolt/Core/Memory.h>

#include "Core/Memory/Memory.h"


namespace fangEngine::physics
{
	namespace
	{
		constexpr const char* JOLT_TAG = "Jolt";

		core::Memory* g_memory = nullptr;


		void* Allocate(size_t size)
		{
			return g_memory->MallocMemory(size, core::enMemoryCategory_Physics, JOLT_TAG);
		}


		void Free(void* block)
		{
			g_memory->FreeMemory(block);
		}


		void* Reallocate(void* block, size_t oldSize, size_t newSize)
		{
			void* newBlock = Allocate(newSize);
			if (newBlock == nullptr) return nullptr;

			if (block != nullptr) {
				std::memcpy(newBlock, block, std::min(oldSize, newSize));
				Free(block);
			}
			return newBlock;
		}


		// 境界に合わせた番地の直前に、MallocMemoryが返した番地を書いておき、返すときに読む
		void* AlignedAllocate(size_t size, size_t alignment)
		{
			void* block = Allocate(size + alignment + sizeof(void*));
			if (block == nullptr) return nullptr;

			const std::uintptr_t blockAddress = reinterpret_cast<std::uintptr_t>(block);
			const std::uintptr_t alignedAddress = (blockAddress + sizeof(void*) + alignment - 1) & ~(alignment - 1);

			void* alignedBlock = reinterpret_cast<void*>(alignedAddress);
			static_cast<void**>(alignedBlock)[-1] = block;
			return alignedBlock;
		}


		void AlignedFree(void* alignedBlock)
		{
			if (alignedBlock == nullptr) return;

			Free(static_cast<void**>(alignedBlock)[-1]);
		}
	} // namespace


	void RegisterJoltAllocator(core::Memory& memory)
	{
		assert(g_memory == nullptr || g_memory == &memory);

		g_memory = &memory;
		JPH::Allocate = Allocate;
		JPH::Reallocate = Reallocate;
		JPH::Free = Free;
		JPH::AlignedAllocate = AlignedAllocate;
		JPH::AlignedFree = AlignedFree;
	}


	void UnregisterJoltAllocator()
	{
		g_memory = nullptr;
	}
} // namespace fangEngine::physics
