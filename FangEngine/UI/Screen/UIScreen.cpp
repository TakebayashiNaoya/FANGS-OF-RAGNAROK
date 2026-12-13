/**
 * @file UIScreen.cpp
 * @brief UIの1画面の実装
 */
#include "UIScreen.h"


namespace fangEngine::ui
{
	UIScreen::UIScreen(core::Memory& memory, int sortOrder, bool isCapturingInput)
		: m_root(memory, "Root")
		, m_sortOrder(sortOrder)
		, m_isCapturingInput(isCapturingInput)
	{
		// 画面いっぱいに広げる
		UITransform& transform = m_root.GetTransform();
		transform.anchorMin = core::Vector2::ZERO;
		transform.anchorMax = core::Vector2::ONE;
	}
} // namespace fangEngine::ui
