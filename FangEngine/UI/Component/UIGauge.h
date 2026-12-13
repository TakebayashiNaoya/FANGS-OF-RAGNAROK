/**
 * @file UIGauge.h
 * @brief 割合で左から塗るゲージの部品。HPバーなどに使う
 */
#pragma once
#include "Core/Math/Vector.h"
#include "UI/Object/IUIComponent.h"


namespace fangEngine::ui
{
	/**
	 * @brief 背景を塗り、その上に左から割合ぶんを塗る部品
	 * @details 色はsRGBの値。
	 */
	class UIGauge final : public IUIComponent
	{
	public:
		UIGauge(const core::Vector4& backgroundColor, const core::Vector4& fillColor);

		/** @brief 塗る割合。0〜1の外は端にそろえる */
		void SetRatio(float ratio);
		float GetRatio() const { return m_ratio; }

		void Render(const UIRect& rect, float scale, render::UIDrawList& drawList) const override;


	private:
		core::Vector4 m_backgroundColor;
		core::Vector4 m_fillColor;
		float         m_ratio = 1.0f;
	};
} // namespace fangEngine::ui
