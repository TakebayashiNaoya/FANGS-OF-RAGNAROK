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

	/**
	 * @brief スティックの遊びを円形に除き、残りを0から1に引き伸ばす
	 * @details 軸ごとに除くと、斜めの入力が軸に吸われるため、長さで除く。
	 * 引き伸ばさないと、遊びを超えた瞬間に値が0からDEAD_ZONEへ跳ぶ。
	 * @param stick -1から1のスティックの傾き
	 * @return 遊びを除いた傾き
	 */
	inline core::Vector2 ApplyRadialDeadZone(const core::Vector2& stick)
	{
		const float length = core::Length(stick);
		if (length <= DEAD_ZONE) return core::Vector2::ZERO;

		const float scale = core::Remap(length, DEAD_ZONE, SATURATION, 0.0f, 1.0f) / length;
		return stick * scale;
	}
} // namespace fangEngine::input
