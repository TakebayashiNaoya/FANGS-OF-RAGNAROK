/**
 * @file UIDrawList.cpp
 * @brief 描くUIのQuadの並びの実装
 */
#include "UIDrawList.h"


namespace fangEngine::render
{
	UIDrawList::UIDrawList(core::Memory& memory)
		: m_quads(memory, core::enMemoryCategory_Render, "UIDrawList")
	{
	}


	void UIDrawList::AddQuad(const UIQuad& quad)
	{
		m_quads.push_back(quad);
	}


	void UIDrawList::Clear()
	{
		m_quads.clear();
	}
} // namespace fangEngine::render
