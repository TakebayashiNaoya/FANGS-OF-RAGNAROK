/**
 * @file PhysicsWorldImpl.h
 * @brief PhysicsWorldの中身。Joltの型を持つため、Physics/の.cppだけが読む。
 */
#pragma once
#include <optional>

#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayerInterfaceTable.h>
#include <Jolt/Physics/Collision/ObjectLayerPairFilterTable.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#ifdef JPH_DEBUG_RENDERER
#include <Jolt/Renderer/DebugRendererSimple.h>
#endif

#include "Core/Log.h"
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"

#include "Physics/PhysicsWorld.h"


// 線はDebug/Profileだけで描く。
#if defined(FANG_DEBUG_OR_PROFILE) != defined(JPH_DEBUG_RENDERER)
#error FANG_DEBUG_OR_PROFILE and JPH_DEBUG_RENDERER must be defined in the same configurations.
#endif


namespace fangEngine::physics
{
	struct PhysicsWorld::Impl
	{
		JPH_OVERRIDE_NEW_DELETE

		static constexpr JPH::uint MAX_BODIES              = 1024;
		static constexpr JPH::uint MAX_BODY_PAIRS          = 1024;
		static constexpr JPH::uint MAX_CONTACT_CONSTRAINTS = 1024;
		static constexpr size_t    TEMPORARY_MEMORY_BYTES  = 10 * 1024 * 1024;

		// エンジンはレイヤーの意味を知らないため、ブロードフェーズのレイヤーは1つにまとめる。
		JPH::BroadPhaseLayerInterfaceTable  broadPhaseLayerInterface{ MAX_COLLISION_LAYERS, 1 };
		JPH::ObjectVsBroadPhaseLayerFilter  objectVsBroadPhaseLayerFilter;
		JPH::ObjectLayerPairFilterTable     objectLayerPairFilter{ MAX_COLLISION_LAYERS };
		JPH::TempAllocatorImpl              temporaryAllocator{ TEMPORARY_MEMORY_BYTES };
		JPH::JobSystemSingleThreaded        jobSystem{ JPH::cMaxPhysicsJobs };
		JPH::PhysicsSystem                  physicsSystem;
		core::Memory&                       memory; // ColliderとCharacterMoverを作るため。

		explicit Impl(core::Memory& memory) : memory(memory) {}

#ifdef JPH_DEBUG_RENDERER
		std::unique_ptr<JPH::DebugRenderer> debugRenderer; // DrawDebugを初めて呼んだときに作る。
#endif

		/** @brief 静的なボディを足し、Colliderに持たせる。 */
		std::unique_ptr<Collider> AddStaticBody(const JPH::Shape* shape, std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, bool isSensor = false);
	};


	inline bool IsValidLayer(std::uint8_t layer)
	{
		if (layer >= MAX_COLLISION_LAYERS) {
			core::LogError(L"当たり判定のレイヤーの番号は0〜31にしてください。");
			return false;
		}
		return true;
	}


	// エンジンは左手系、Joltは右手系だが、当たりの結果は変わらないため、数はそのまま渡す。
	inline JPH::Vec3 ToJoltVector(const core::Vector3& vector) { return JPH::Vec3(vector.x, vector.y, vector.z); }

	inline core::Vector3 ToVector3(JPH::Vec3Arg vector) { return core::Vector3(vector.GetX(), vector.GetY(), vector.GetZ()); }

	inline JPH::Quat ToJoltQuaternion(const core::Quaternion& rotation) { return JPH::Quat(rotation.x, rotation.y, rotation.z, rotation.w); }

	inline core::Quaternion ToQuaternion(JPH::QuatArg rotation) { return core::Quaternion{ rotation.GetX(), rotation.GetY(), rotation.GetZ(), rotation.GetW() }; }

	inline JPH::BodyID ToJoltBodyId(BodyId body) { return JPH::BodyID(body.value); }

	// ボディのUserDataに持ち主の番地を入れておき、当たった結果で返す。
	inline JPH::uint64 ToUserData(gameObject::IGameObject* owner) { return reinterpret_cast<JPH::uint64>(owner); }

	inline gameObject::IGameObject* ToOwner(JPH::uint64 userData) { return reinterpret_cast<gameObject::IGameObject*>(userData); }


	inline std::optional<JPH::Vec3> ToMovement(const core::Vector3& direction, float maxDistance)
	{
		const float directionLength = core::Length(direction);
		if (directionLength < core::NEARLY_EQUAL_TOLERANCE) return std::nullopt;

		return ToJoltVector(direction / directionLength * maxDistance);
	}
} // namespace fangEngine::physics
