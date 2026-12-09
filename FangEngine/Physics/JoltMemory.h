/**
 * @file JoltMemory.h
 * @brief Joltの確保をcore::Memoryに通す関数
 */
#pragma once


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::physics
{
	/**
	 * @brief Joltの確保と解放をmemoryに通す
	 * @details Joltは確保の関数をプロセスに1組しか持てないため、届け先のmemoryも1つだけ覚える。
	 * 別のmemoryを渡すとassertで止まる。
	 */
	void RegisterJoltAllocator(core::Memory& memory);

	/** @brief 覚えたmemoryを忘れる。最後のPhysicsWorldが壊れるときに呼ぶ */
	void UnregisterJoltAllocator();
} // namespace fangEngine::physics
