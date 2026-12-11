/**
 * @file OzzResource.h
 * @brief SkeletonとAnimationClipの中身。ozzの型はAnimationの中だけで使う
 */
#pragma once
#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/skeleton.h>
#include "Animation/AnimationClip.h"
#include "Animation/Skeleton.h"
#include "Core/Memory/MemoryObject.h"


namespace fangEngine::animation
{
	struct Skeleton::Impl : public core::MemoryObject
	{
		ozz::animation::Skeleton skeleton;
	};


	struct AnimationClip::Impl : public core::MemoryObject
	{
		ozz::animation::Animation animation;
	};
} // namespace fangEngine::animation
