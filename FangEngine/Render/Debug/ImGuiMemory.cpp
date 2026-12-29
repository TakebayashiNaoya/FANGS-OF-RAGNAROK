/**
 * @file ImGuiMemory.cpp
 * @brief ImGuiの確保をcore::Memoryに通す関数の実装
 */
#include "ImGuiMemory.h"

#include "imgui.h"

#include "Core/Memory/Memory.h"


namespace fangEngine::render
{
	namespace
	{
		constexpr const char* IMGUI_TAG = "ImGui";


		void* Allocate(size_t size, void* userData)
		{
			return static_cast<core::Memory*>(userData)->MallocMemory(size, core::enMemoryCategory_Debug, IMGUI_TAG);
		}


		void Free(void* block, void* userData)
		{
			static_cast<core::Memory*>(userData)->FreeMemory(block);
		}
	} // namespace


	void RegisterImGuiAllocator(core::Memory& memory)
	{
		ImGui::SetAllocatorFunctions(Allocate, Free, &memory);
	}
} // namespace fangEngine::render
