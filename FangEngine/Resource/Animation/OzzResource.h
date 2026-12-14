/**
 * @file OzzResource.h
 * @brief SkeletonとAnimationClipの中身。ozzの型はAnimationの中だけで使う
 */
#pragma once
#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/skeleton.h>
#include <ozz/animation/runtime/track.h>
#include "Resource/Animation/AnimationClip.h"
#include "Resource/Animation/Skeleton.h"
#include "Core/Memory/MemoryObject.h"


namespace fangEngine::resource
{
	struct Skeleton::Impl : public core::MemoryObject
	{
		ozz::animation::Skeleton skeleton;
	};


	struct AnimationClip::Impl : public core::MemoryObject
	{
		ozz::animation::Animation       animation;
		ozz::animation::Float3Track     rootPositionTrack; // rootMotionのクリップだけ中身がある
		ozz::animation::QuaternionTrack rootRotationTrack;
	};
} // namespace fangEngine::resource
