/**
 * @file JoltShape.h
 * @brief Joltの形を作る関数。Joltの型を持つため、Physics/の.cppだけが読む
 */
#pragma once
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <cstdint>
#include <span>
#include "Core/Math/Vector.h"


namespace fangEngine::physics
{
	/**
	 * @brief Joltの形を作る
	 */
	JPH::RefConst<JPH::Shape> CreateBoxShape(const core::Vector3& size);
	JPH::RefConst<JPH::Shape> CreateSphereShape(float radius);
	JPH::RefConst<JPH::Shape> CreateCapsuleShapeAtFeet(float radius, float height);
	JPH::RefConst<JPH::Shape> CreateMeshShape(std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices);
} // namespace fangEngine::physics
