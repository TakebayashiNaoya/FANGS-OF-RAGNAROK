/**
 * @file OzzMath.h
 * @brief ozzの数学の型をエンジンの型へ写す関数
 */
#pragma once
#include <ozz/base/maths/simd_math.h>

#include "Core/Math/Matrix.h"


namespace fangEngine::animation
{
	/**
	 * @brief ozzの行列をエンジンの行列へ写す
	 * @details ozzは列ベクトルで列ごとに並べ、エンジンは行ベクトルで行ごとに並べる。どちらも16個の並びは同じになるため、列をそのまま行へ写す。
	 */
	inline core::Matrix ToMatrix(const ozz::math::Float4x4& matrix)
	{
		core::Matrix result{};
		ozz::math::StorePtrU(matrix.cols[0], &result.elements._11);
		ozz::math::StorePtrU(matrix.cols[1], &result.elements._21);
		ozz::math::StorePtrU(matrix.cols[2], &result.elements._31);
		ozz::math::StorePtrU(matrix.cols[3], &result.elements._41);
		return result;
	}
} // namespace fangEngine::animation
