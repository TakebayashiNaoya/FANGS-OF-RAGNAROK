/**
 * @file UITransform.h
 * @brief UIのRectと置き方と、置き方からRectを出す計算
 */
#pragma once
#include "Core/Math/Vector.h"


namespace fangEngine::ui
{
	/**
	 * @brief UIのRect。単位はバックバッファのピクセルで、原点は左上
	 */
	struct UIRect
	{
		core::Vector2 min; // 左上の角
		core::Vector2 max; // 右下の角

		constexpr core::Vector2 GetSize() const { return max - min; }

		/** @brief 左上(0,0)、右下(1,1)とした割合の点 */
		constexpr core::Vector2 GetPoint(const core::Vector2& ratio) const
		{
			return core::Vector2{ min.x + (max.x - min.x) * ratio.x, min.y + (max.y - min.y) * ratio.y };
		}
	};




	/*************************************************************/


	/** @brief レイアウトの数字を書くときの、基準の画面の高さ。ピクセル */
	constexpr float REFERENCE_HEIGHT = 1080.0f;


	/**
	 * @brief 親のRectに対する置き方
	 * @details アンカーとピボットは、左上を(0,0)とした割合（0〜1）。
	 */
	struct UITransform
	{
		core::Vector2 anchorMin{ 0.5f, 0.5f };	// 左上のアンカー（親のRectの中）
		core::Vector2 anchorMax{ 0.5f, 0.5f };	// 右下のアンカー（親のRectの中）
		core::Vector2 pivot{ 0.5f, 0.5f };
		core::Vector2 position;
		core::Vector2 size;						// 大きさ（アンカーに幅があればその幅との差）
	};


	/**
	 * @brief 基準の高さの数字を、今のバックバッファのピクセルに直す倍率
	 */
	float CalculateUIScale(float backBufferHeight);

	/**
	 * @brief 置き方と親のRectから、自分のRectを出す
	 * @param scale CalculateUIScaleの倍率
	 */
	UIRect CalculateRect(const UITransform& transform, const UIRect& parentRect, float scale);
} // namespace fangEngine::ui
