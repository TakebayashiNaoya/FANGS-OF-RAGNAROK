/**
 * @file AnimationSystem.cpp
 * @brief アニメーションをまとめて動かす仕組みの実装
 */
#include "AnimationSystem.h"
#include "Ozz/OzzMemory.h"


namespace fangEngine::animation
{
	AnimationSystem::AnimationSystem(core::Memory& memory)
	{
		RegisterOzzAllocator(memory);
	}


	AnimationSystem::~AnimationSystem()
	{
		UnregisterOzzAllocator();
	}
} // namespace fangEngine::animation
