/**
 * @file OzzMemory.h
 * @brief ozz-animationの確保をcore::Memoryに通す関数
 */
#pragma once


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::animation
{
	/**
	 * @brief ozzの確保と解放をmemoryのアニメの種類に通す
	 * @details ozzは確保の係をプロセスに1つしか持てないため、届け先のmemoryも1つだけ覚える。
	 */
	void RegisterOzzAllocator(core::Memory& memory);

	/** @brief 覚えたmemoryを忘れ、ozzの確保を元の係に戻す */
	void UnregisterOzzAllocator();
} // namespace fangEngine::animation
