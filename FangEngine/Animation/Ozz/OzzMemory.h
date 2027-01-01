/**
 * @file OzzMemory.h
 * @brief ozz-animationの確保をcore::Memoryに通す関数
 */
#pragma once


namespace fangEngine::animation
{
	/**
	 * @brief ozzの確保と解放をcore::Memoryのアニメの種類に通す
	 * @details ozzは確保の係をプロセスに1つしか持てないため、外す前にもう一度呼ぶとassertで止まる。
	 */
	void RegisterOzzAllocator();

	/** @brief ozzの確保を元の係に戻す */
	void UnregisterOzzAllocator();
} // namespace fangEngine::animation
