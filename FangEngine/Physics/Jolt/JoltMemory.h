/**
 * @file JoltMemory.h
 * @brief Joltの確保をcore::Memoryに通す関数
 */
#pragma once


namespace fangEngine::physics
{
	/** @brief Joltの確保と解放をcore::Memoryに通す。最初のPhysicsWorldがJoltの物を作る前に呼ぶ */
	void RegisterJoltAllocator();
} // namespace fangEngine::physics
