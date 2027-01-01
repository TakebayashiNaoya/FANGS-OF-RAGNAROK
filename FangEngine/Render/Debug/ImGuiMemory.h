/**
 * @file ImGuiMemory.h
 * @brief ImGuiの確保をcore::Memoryに通す関数
 */
#pragma once


namespace fangEngine::render
{
	/** @brief ImGuiの確保と解放をcore::Memoryの開発用の種類に通す。ImGui::CreateContextより前に呼ぶ */
	void RegisterImGuiAllocator();
} // namespace fangEngine::render
