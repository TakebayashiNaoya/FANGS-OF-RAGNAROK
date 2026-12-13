/**
 * @file UIGauge.cpp
 * @brief 割合で左から塗るゲージの部品の実装
 */
#include "UIGauge.h"
#include <algorithm>
#include "Render/UI/UIDrawList.h"


namespace fangEngine::ui
{
	UIGauge::UIGauge(const core::Vector4& backgroundColor, const core::Vector4& fillColor)
		: m_backgroundColor(backgroundColor)
		, m_fillColor(fillColor)
	{
	}


	void UIGauge::SetRatio(float ratio)
	{
		// HPが減りすぎて負になっても、はみ出して描かないようにする
		m_ratio = std::clamp(ratio, 0.0f, 1.0f);
	}


	void UIGauge::Render(const UIRect& rect, float scale, render::UIDrawList& drawList) const
	{
		// 背景
		render::UIQuad background;
		background.min = rect.min;
		background.max = rect.max;
		background.color = m_backgroundColor;
		drawList.AddQuad(background);

		// 左から割合ぶん
		if (m_ratio <= 0.0f) return;
		render::UIQuad fill;
		fill.min = rect.min;
		fill.max = core::Vector2{ rect.min.x + (rect.max.x - rect.min.x) * m_ratio, rect.max.y };
		fill.color = m_fillColor;
		drawList.AddQuad(fill);
	}
} // namespace fangEngine::ui
