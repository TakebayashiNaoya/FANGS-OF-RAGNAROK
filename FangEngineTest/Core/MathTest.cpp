/**
 * @file MathTest.cpp
 * @brief Vector3とQuaternionの、向きが左手系になっているかのテスト
 */
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::core;


	TEST_CASE("Cross(RIGHT, UP)はFORWARDになる")
	{
		const Vector3 result = Cross(Vector3::RIGHT, Vector3::UP);
		INFO("result = ", result);
		CHECK(IsNear(result, Vector3::FORWARD));
	}


	TEST_CASE("UPの周りに正の角度で回すと、上から見て時計回りに回る")
	{
		const Quaternion rotation = Quaternion::AngleAxis(Vector3::UP, DegreesToRadians(90.0f));
		const Vector3 result = Rotate(rotation, Vector3::FORWARD);
		INFO("result = ", result);
		CHECK(IsNear(result, Vector3::RIGHT));
	}
} // namespace fangEngine::test
