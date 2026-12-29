/**
 * @file OzzMemory.cpp
 * @brief ozz-animationの確保をcore::Memoryに通す関数の実装
 */
#include "OzzMemory.h"

#include <cassert>
#include <cstdint>

#include <ozz/base/memory/allocator.h>

#include "Core/Memory/Memory.h"


namespace fangEngine::animation
{
	namespace
	{
		constexpr const char* OZZ_TAG = "ozz";


		/**
		 * @brief ozzの確保の係
		 * @details ozzは境界を指定して確保するため、境界に合わせた番地の直前に、MallocMemoryが返した番地を書いておく。
		 */
		class OzzAllocator : public ozz::memory::Allocator
		{
		public:
			core::Memory* memory = nullptr; // 届け先。登録のときに入れる

			void* Allocate(size_t size, size_t alignment) override
			{
				void* block = memory->MallocMemory(size + alignment + sizeof(void*), core::enMemoryCategory_Animation, OZZ_TAG);
				if (block == nullptr) return nullptr;

				const std::uintptr_t blockAddress = reinterpret_cast<std::uintptr_t>(block);
				const std::uintptr_t alignedAddress = (blockAddress + sizeof(void*) + alignment - 1) & ~(alignment - 1);

				void* alignedBlock = reinterpret_cast<void*>(alignedAddress);
				static_cast<void**>(alignedBlock)[-1] = block;
				return alignedBlock;
			}

			void Deallocate(void* alignedBlock) override
			{
				if (alignedBlock == nullptr) return;
				core::Memory::FreeMemory(static_cast<void**>(alignedBlock)[-1]);
			}
		};


		// 係はプロセスに1つだけ置く。登録を外すときのため、元の係も覚えておく
		OzzAllocator            g_allocator;
		ozz::memory::Allocator* g_previousAllocator = nullptr;
	} // namespace


	void RegisterOzzAllocator(core::Memory& memory)
	{
		assert(g_allocator.memory == nullptr);

		g_allocator.memory = &memory;
		g_previousAllocator = ozz::memory::SetDefaulAllocator(&g_allocator);
	}


	void UnregisterOzzAllocator()
	{
		if (g_allocator.memory == nullptr) return;

		ozz::memory::SetDefaulAllocator(g_previousAllocator);
		g_allocator.memory = nullptr;
	}
} // namespace fangEngine::animation
