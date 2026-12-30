/**
 * @file UIDrawList.h
 * @brief 1フレームに描くUIのQuadを、描く順に集める入れ物
 */
#pragma once
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"

#include "UIQuad.h"


namespace fangEngine::render
{
	/**
	 * @brief 描くUIのQuadの並び
	 * @details 足した順がそのまま描く順になる。
	 * GPUには触らないため、UIPassがなくても中身を確かめられる。
	 */
	class UIDrawList : private core::Noncopyable
	{
	public:
		explicit UIDrawList(core::Memory& memory);

		void AddQuad(const UIQuad& quad);
		const core::Vector<UIQuad>& GetQuads() const { return m_quads; }

		/** @brief 描き終わったフレームのQuadを捨てる */
		void Clear();


	private:
		core::Vector<UIQuad> m_quads;
	};
} // namespace fangEngine::render
