/**
 * @file TestHelper.h
 * @brief テストで使う比較と、失敗したときの値の表示
 */
#pragma once
#include <cmath>
#include <string>
#include "Core/Math/Vector.h"
#include "doctest.h"


namespace fangEngine::test
{
	constexpr float DEFAULT_TOLERANCE = 1e-5f;


	inline bool IsNear(const core::Vector3& a, const core::Vector3& b, float tolerance = DEFAULT_TOLERANCE)
	{
		return std::abs(a.x - b.x) <= tolerance
			&& std::abs(a.y - b.y) <= tolerance
			&& std::abs(a.z - b.z) <= tolerance;
	}
} // namespace fangEngine::test


// 失敗したとき、CHECKの式に出てくるVector3を(x, y, z)で表示する
template <>
struct doctest::StringMaker<fangEngine::core::Vector3>
{
	static doctest::String convert(const fangEngine::core::Vector3& vector)
	{
		const std::string text = "(" + std::to_string(vector.x) + ", " + std::to_string(vector.y) + ", " + std::to_string(vector.z) + ")";
		return doctest::String(text.c_str());
	}
};
