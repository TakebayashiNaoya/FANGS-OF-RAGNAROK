/**
 * @file ImGuiMemory.h
 * @brief ImGuiの確保をcore::Memoryに通す関数
 */
#pragma once


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::render
{
	/**
	 * @brief ImGuiの確保と解放をmemoryの開発用に通す
	 * @details ImGui::CreateContextより前に呼ぶ。届け先はImGuiが持つため、memoryはImGuiの最後の解放まで残す。
	 */
	void RegisterImGuiAllocator(core::Memory& memory);
} // namespace fangEngine::render
