/**
 * @file AnimationSystem.cpp
 * @brief アニメーションをまとめて動かす仕組みの実装
 */
#include "AnimationSystem.h"

#include "Core/Log.h"

#include "Animator.h"
#include "Ozz/OzzMemory.h"


namespace fangEngine::animation
{
	AnimationSystem::AnimationSystem(core::Memory& memory)
		: m_memory(memory)
		, m_animators(memory, core::enMemoryCategory_Animation, "AnimationSystem")
	{
		RegisterOzzAllocator(memory);
	}


	AnimationSystem::~AnimationSystem()
	{
		UnregisterOzzAllocator();
	}


	std::unique_ptr<Animator> AnimationSystem::CreateAnimator(const resource::AnimationSet& animationSet, const resource::Model& model, render::ModelRender& modelRender)
	{
		// 枠を先に取り、番号をAnimatorに覚えさせてから番地を入れる
		const AnimatorId animatorId = m_animators.Add(nullptr);
		if (animatorId == INVALID_ANIMATOR_ID) {
			core::LogError(L"AnimationSystemの枠が足りません。");
			return nullptr;
		}

		auto animator = std::unique_ptr<Animator>(new (m_memory, core::enMemoryCategory_Animation, "Animator") Animator(m_memory, *this, animatorId, animationSet, model, modelRender));
		m_animators[animatorId] = animator.get();
		return animator;
	}


	void AnimationSystem::Advance(float deltaTime)
	{
		for (AnimatorId animatorId = 0; animatorId < MAX_ANIMATOR_COUNT; ++animatorId)
		{
			if (m_animators.IsAllocated(animatorId) == false) continue;
			m_animators[animatorId]->Advance(deltaTime);
		}
	}


	void AnimationSystem::Evaluate()
	{
		for (AnimatorId animatorId = 0; animatorId < MAX_ANIMATOR_COUNT; ++animatorId)
		{
			if (m_animators.IsAllocated(animatorId) == false) continue;
			m_animators[animatorId]->Evaluate();
		}
	}


	void AnimationSystem::RemoveAnimator(AnimatorId animatorId)
	{
		m_animators.Remove(animatorId);
	}
} // namespace fangEngine::animation
