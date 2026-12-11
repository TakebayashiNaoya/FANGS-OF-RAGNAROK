/**
 * @file AnimationSystem.h
 * @brief アニメーションをまとめて動かす仕組み
 */
#pragma once
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::animation
{
	/**
	 * @brief アニメーションをまとめて動かす仕組み
	 * @details ozzの確保をmemoryに通す。骨格とクリップを読む前に作るため、ResourceManagerより先に作る。
	 */
	class AnimationSystem : private core::Noncopyable
	{
	public:
		explicit AnimationSystem(core::Memory& memory);
		~AnimationSystem();
	};
} // namespace fangEngine::animation
