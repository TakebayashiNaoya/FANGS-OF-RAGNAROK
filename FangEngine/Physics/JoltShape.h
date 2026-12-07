/**
 * @file JoltShape.h
 * @brief Joltの形を作る関数。Joltの型を持つため、Physics/の.cppだけが読む
 */
#pragma once
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include "Core/Math/Vector.h"


namespace fangEngine::physics
{
	// sizeは全幅。作れなければnullptr
	JPH::RefConst<JPH::Shape> CreateBoxShape(const core::Vector3& size);

	// 足元が原点になるカプセル。heightは半球を含めた全高
	JPH::RefConst<JPH::Shape> CreateCapsuleShapeAtFeet(float radius, float height);
} // namespace fangEngine::physics
