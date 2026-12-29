/**
 * @file JoltShape.h
 * @brief Joltの形を作る関数。Joltの型を持つため、Physics/の.cppだけが読む。
 */
#pragma once
#include <cstdint>
#include <span>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>

#include "Core/Math/Vector.h"


namespace fangEngine::physics
{
	/**
	 * @brief Joltの形を作る。
	 */
	JPH::RefConst<JPH::Shape> CreateBoxShape(const core::Vector3& size);
	JPH::RefConst<JPH::Shape> CreateSphereShape(float radius);
	JPH::RefConst<JPH::Shape> CreateCapsuleShapeAtFeet(float radius, float height);
	JPH::RefConst<JPH::Shape> CreateCapsuleShape(float radius, const core::Vector3& pointA, const core::Vector3& pointB);
	JPH::RefConst<JPH::Shape> CreateMeshShape(std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices);

	// Joltのカプセルはy軸に沿って立つため、両端の半球の中心から、カプセルの中心と回転を出す。
	JPH::RMat44 GetCapsuleTransform(const core::Vector3& pointA, const core::Vector3& pointB);
} // namespace fangEngine::physics
