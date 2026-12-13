/**
 * @file UITransform.h
 * @brief UIの置き方と、そこから四角を出す計算
 */
#pragma once
#include "Core/Math/Vector.h"
#include "UIRect.h"


namespace fangEngine::ui
{
	/** @brief レイアウトの数字を書くときの、基準の画面の高さ。ピクセル */
	constexpr float REFERENCE_HEIGHT = 1080.0f;


	/**
	 * @brief 親の四角に対する置き方
	 * @details anchorMin、anchorMax、pivotは0〜1の割合で、左上が(0, 0)。
	 * positionとsizeは基準の高さでのピクセル。
	 * アンカーが点(anchorMin == anchorMax)ならsizeが大きさになり、幅があればsizeはアンカーの四角との差になる。
	 */
	struct UITransform
	{
		core::Vector2 anchorMin{ 0.5f, 0.5f }; // 親の四角の中で、自分の左上を付ける点
		core::Vector2 anchorMax{ 0.5f, 0.5f }; // 親の四角の中で、自分の右下を付ける点
		core::Vector2 pivot{ 0.5f, 0.5f };     // 自分の四角の中で、positionが指す点
		core::Vector2 position;                // アンカーからpivotまでのずれ
		core::Vector2 size;                    // 大きさ。アンカーに幅があれば、その幅との差
	};


	/**
	 * @brief 基準の高さの数字を、今のバックバッファのピクセルに直す倍率
	 * @param backBufferHeight バックバッファの高さ。ピクセル
	 */
	float CalculateUIScale(float backBufferHeight);

	/**
	 * @brief 置き方と親の四角から、自分の四角を出す
	 * @param scale CalculateUIScaleの倍率
	 */
	UIRect CalculateRect(const UITransform& transform, const UIRect& parentRect, float scale);
} // namespace fangEngine::ui
