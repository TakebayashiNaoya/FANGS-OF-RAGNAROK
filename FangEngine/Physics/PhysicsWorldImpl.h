/**
 * @file PhysicsWorldImpl.h
 * @brief PhysicsWorldの中身。Joltの型を持つため、Physics/の.cppだけが読む
 */
#pragma once
#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayerInterfaceTable.h>
#include <Jolt/Physics/Collision/ObjectLayerPairFilterTable.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <vector>
#include "Core/Log.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "Physics/PhysicsWorld.h"


namespace JPH
{
	class CharacterVirtual;
}


namespace fangEngine::physics
{
	struct PhysicsWorld::Impl
	{
		static constexpr JPH::uint MAX_BODIES              = 1024;
		static constexpr JPH::uint MAX_BODY_PAIRS          = 1024;
		static constexpr JPH::uint MAX_CONTACT_CONSTRAINTS = 1024;
		static constexpr size_t    TEMPORARY_MEMORY_BYTES  = 10 * 1024 * 1024;

		// エンジンは層の意味を知らないため、ブロードフェーズの層は1つにまとめる
		JPH::BroadPhaseLayerInterfaceTable  broadPhaseLayerInterface{ MAX_COLLISION_LAYERS, 1 };
		JPH::ObjectVsBroadPhaseLayerFilter  objectVsBroadPhaseLayerFilter;
		JPH::ObjectLayerPairFilterTable     objectLayerPairFilter{ MAX_COLLISION_LAYERS };
		JPH::TempAllocatorImpl              temporaryAllocator{ TEMPORARY_MEMORY_BYTES };
		JPH::JobSystemSingleThreaded        jobSystem{ JPH::cMaxPhysicsJobs };
		JPH::PhysicsSystem                  physicsSystem;

		// CharacterVirtualは世界に登録されないため、線を描くときのために自分で覚えておく
		std::vector<const JPH::CharacterVirtual*> characters;
	};


	inline bool IsValidLayer(std::uint8_t layer)
	{
		if (layer >= MAX_COLLISION_LAYERS) {
			core::LogError(L"当たりの層の番号は0〜31にしてください。");
			return false;
		}
		return true;
	}


	// エンジンは左手系、Joltは右手系だが、当たりの結果は変わらないため、数はそのまま渡す
	inline JPH::Vec3 ToJoltVector(const core::Vector3& vector) { return JPH::Vec3(vector.x, vector.y, vector.z); }

	inline core::Vector3 ToVector3(JPH::Vec3Arg vector) { return core::Vector3(vector.GetX(), vector.GetY(), vector.GetZ()); }

	inline JPH::Quat ToJoltQuaternion(const core::Quaternion& rotation) { return JPH::Quat(rotation.x, rotation.y, rotation.z, rotation.w); }

	inline JPH::BodyID ToJoltBodyId(BodyId body) { return JPH::BodyID(body.value); }
} // namespace fangEngine::physics
