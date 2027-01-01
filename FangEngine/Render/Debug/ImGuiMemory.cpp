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


		void* Allocate(size_t size, void*)
		{
			return core::Memory::GetInstance().MallocMemory(size, core::enMemoryCategory_Debug, IMGUI_TAG);
		}


		void Free(void* block, void*)
		{
			core::Memory::GetInstance().FreeMemory(block);
		}
	} // namespace


	void RegisterImGuiAllocator()
	{
		ImGui::SetAllocatorFunctions(Allocate, Free);
	}
} // namespace fangEngine::render
