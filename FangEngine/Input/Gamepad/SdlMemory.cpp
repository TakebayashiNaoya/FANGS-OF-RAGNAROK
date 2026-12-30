/**
 * @file SdlMemory.cpp
 * @brief SDLの確保をcore::Memoryに通す関数の実装
 */
#include "SdlMemory.h"

#include <cassert>
#include <cstdint>
#include <cstring>

#include <SDL3/SDL.h>

#include "Core/Log.h"
#include "Core/Memory/Memory.h"


namespace fangEngine::input
{
	namespace
	{
		constexpr const char* SDL_TAG = "SDL";

		// SDL_Quitのあとの確保は書き間違いのため止める。
		// 解放はスレッドが終わるときにSDLが片付けで呼ぶため捨てる。
		core::Memory* g_memory = nullptr;


		void* SDLCALL Allocate(size_t size)
		{
			assert(g_memory != nullptr);

			return g_memory->MallocMemory(size, core::enMemoryCategory_Other, SDL_TAG);
		}


		void* SDLCALL AllocateZeroed(size_t count, size_t size)
		{
			if (count > SIZE_MAX / size) return nullptr;

			void* block = Allocate(count * size);
			if (block == nullptr) return nullptr;

			std::memset(block, 0, count * size);
			return block;
		}


		void* SDLCALL Reallocate(void* block, size_t size)
		{
			assert(g_memory != nullptr);

			return g_memory->ReallocMemory(block, size, core::enMemoryCategory_Other, SDL_TAG);
		}


		void SDLCALL Free(void* block)
		{
			if (g_memory == nullptr) return;

			core::Memory::FreeMemory(block);
		}
	} // namespace


	void RegisterSdlAllocator(core::Memory& memory)
	{
		assert(g_memory == nullptr || g_memory == &memory);

		g_memory = &memory;
		if (SDL_SetMemoryFunctions(Allocate, AllocateZeroed, Reallocate, Free) == false) {
			core::LogError(L"SDLの確保の関数の差し替えに失敗しました。");
		}
	}


	void UnregisterSdlAllocator()
	{
		g_memory = nullptr;
	}
} // namespace fangEngine::input
