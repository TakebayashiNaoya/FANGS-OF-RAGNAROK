/**
 * @file DeadZone.h
 * @brief スティックの遊びを除く関数をまとめたファイル
 */
#pragma once
#include "Core/Math/Math.h"
#include "Core/Math/Vector.h"


namespace fangEngine::input
{
	constexpr float DEAD_ZONE  = 0.24f; // これより小さい傾きは0にする
	constexpr float SATURATION = 0.95f; // これより大きい傾きは1にする

	/** @brief スティックの遊びを円形に除き、残りを0から1に引き伸ばす */
	inline core::Vector2 ApplyRadialDeadZone(const core::Vector2& stick)
	{
		const float length = core::Length(stick);
		if (length <= DEAD_ZONE) return core::Vector2::ZERO;

		const float scale = core::Remap(length, DEAD_ZONE, SATURATION, 0.0f, 1.0f) / length;
		return stick * scale;
	}
} // namespace fangEngine::input
