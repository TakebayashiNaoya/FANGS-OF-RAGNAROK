/**
 * @file UITransform.cpp
 * @brief UIの置き方からRectを出す計算の実装
 */
#include "UITransform.h"


namespace fangEngine::ui
{
	float CalculateUIScale(float backBufferHeight)
	{
		return backBufferHeight / REFERENCE_HEIGHT;
	}


	UIRect CalculateRect(const UITransform& transform, const UIRect& parentRect, float scale)
	{
		// 親のRectの中で、アンカーが指す2つの点
		const core::Vector2 anchorMinPoint = parentRect.GetPoint(transform.anchorMin);
		const core::Vector2 anchorMaxPoint = parentRect.GetPoint(transform.anchorMax);

		// pivotより左上に出るぶんと、右下に出るぶん
		const core::Vector2 beforePivot{ transform.pivot.x * transform.size.x, transform.pivot.y * transform.size.y };
		const core::Vector2 afterPivot = transform.size - beforePivot;

		return UIRect{
			anchorMinPoint + (transform.position - beforePivot) * scale,
			anchorMaxPoint + (transform.position + afterPivot) * scale,
		};
	}
} // namespace fangEngine::ui
