/**
 * @file PhysicsWorld.cpp
 * @brief 物理の世界の実装
 */
#include "PhysicsWorld.h"
#include "Physics/PhysicsWorldImpl.h"
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/IssueReporting.h>
#include <Jolt/Core/Memory.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/RegisterTypes.h>
#include <cstdarg>
#include <cstdio>
#include <iterator>
#include "Core/Log.h"


namespace fangEngine::physics
{
	namespace
	{
		constexpr float FIXED_STEP_SECONDS   = 1.0f / 60.0f;
		constexpr int   MAX_STEPS_PER_FRAME  = 2;
		constexpr float MIN_DIRECTION_LENGTH = 1e-5f;

		// Joltの型の登録はプロセスに1つしかないため、世界の数を数えて最初と最後だけ行う
		int g_worldCount = 0;


		void LogJoltError(const char* text)
		{
			wchar_t wideText[1024]{};
			MultiByteToWideChar(CP_UTF8, 0, text, -1, wideText, static_cast<int>(std::size(wideText)) - 1);
			core::LogError(wideText);
		}


		void TraceToLog(const char* format, ...)
		{
			char text[1024]{};
			va_list arguments;
			va_start(arguments, format);
			std::vsnprintf(text, sizeof(text), format, arguments);
			va_end(arguments);
			LogJoltError(text);
		}


#ifdef JPH_ENABLE_ASSERTS
		bool AssertFailedToLog(const char* expression, const char* message, const char* file, JPH::uint line)
		{
			char text[1024]{};
			std::snprintf(text, sizeof(text), "%s:%u: (%s) %s", file, line, expression, message != nullptr ? message : "");
			LogJoltError(text);
			// デバッガーがないと止めても誰も気づかないため、あるときだけ止める
			return IsDebuggerPresent() != FALSE;
		}
#endif


		bool IsValidLayer(std::uint8_t layer)
		{
			if (layer >= MAX_COLLISION_LAYERS) {
				core::LogError(L"当たりの層の番号は0〜31にしてください。");
				return false;
			}
			return true;
		}
	} // namespace


	PhysicsWorld::PhysicsWorld()
	{
		if (g_worldCount == 0) {
			// RegisterTypesは定義の食い違いをTraceで知らせてから止まるため、先に差し替える
			JPH::RegisterDefaultAllocator();
			JPH::Trace = TraceToLog;
			JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = AssertFailedToLog;)

			JPH::Factory::sInstance = new JPH::Factory();
			JPH::RegisterTypes();
		}
		++g_worldCount;

		m_impl = std::make_unique<Impl>();
		m_impl->physicsSystem.Init(
			Impl::MAX_BODIES,
			0, // 本体のミューテックスの数。0はJoltが決める
			Impl::MAX_BODY_PAIRS,
			Impl::MAX_CONTACT_CONSTRAINTS,
			m_impl->broadPhaseLayerInterface,
			m_impl->objectVsBroadPhaseLayerFilter,
			m_impl->objectLayerPairFilter
		);
	}


	PhysicsWorld::~PhysicsWorld()
	{
		// 型の登録を消す前に、世界の中身を片付ける
		m_impl.reset();

		--g_worldCount;
		if (g_worldCount == 0) {
			JPH::UnregisterTypes();
			delete JPH::Factory::sInstance;
			JPH::Factory::sInstance = nullptr;
		}
	}


	void PhysicsWorld::SetLayersCollide(std::uint8_t layerA, std::uint8_t layerB, bool collide)
	{
		if (IsValidLayer(layerA) == false || IsValidLayer(layerB) == false) return;

		if (collide) {
			m_impl->objectLayerPairFilter.EnableCollision(layerA, layerB);
		}
		else {
			m_impl->objectLayerPairFilter.DisableCollision(layerA, layerB);
		}
	}


	bool PhysicsWorld::GetLayersCollide(std::uint8_t layerA, std::uint8_t layerB) const
	{
		if (IsValidLayer(layerA) == false || IsValidLayer(layerB) == false) return false;

		return m_impl->objectLayerPairFilter.ShouldCollide(layerA, layerB);
	}


	BodyId PhysicsWorld::CreateBox(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& size)
	{
		if (IsValidLayer(layer) == false) return BodyId{};
		if (size.x <= 0.0f || size.y <= 0.0f || size.z <= 0.0f) {
			core::LogError(L"箱の大きさは0より大きくしてください。");
			return BodyId{};
		}

		// Joltの箱は中心から面までの長さで作るため、全幅を半分にする
		const JPH::BoxShapeSettings shape(ToJoltVector(size * 0.5f));
		// 参照の数が0になったときにdeleteされないよう、ローカル変数だと印を付ける
		shape.SetEmbedded();
		const JPH::BodyCreationSettings settings(
			&shape,
			ToJoltVector(position),
			ToJoltQuaternion(rotation),
			JPH::EMotionType::Static,
			layer
		);

		const JPH::BodyID body = m_impl->physicsSystem.GetBodyInterface().CreateAndAddBody(settings, JPH::EActivation::DontActivate);
		if (body.IsInvalid()) {
			core::LogError(L"本体の数が上限に達したため、箱を作れませんでした。");
			return BodyId{};
		}
		return BodyId{ body.GetIndexAndSequenceNumber() };
	}


	void PhysicsWorld::Destroy(BodyId body)
	{
		// Joltは消したIDを消し直すと止まるため、世界にある本体だけ消す
		if (IsValid(body) == false) return;

		JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();
		bodyInterface.RemoveBody(ToJoltBodyId(body));
		bodyInterface.DestroyBody(ToJoltBodyId(body));
	}


	bool PhysicsWorld::IsValid(BodyId body) const
	{
		if (body.value == BodyId::INVALID_VALUE) return false;

		return m_impl->physicsSystem.GetBodyInterface().IsAdded(ToJoltBodyId(body));
	}


	bool PhysicsWorld::Raycast(const core::Vector3& start, const core::Vector3& direction, float maxDistance, std::uint8_t layer, RaycastResult& result) const
	{
		if (IsValidLayer(layer) == false) return false;

		const float directionLength = core::Length(direction);
		// 長さ0では向きが決まらないため、調べずに外れにする
		if (directionLength < MIN_DIRECTION_LENGTH) return false;

		// Joltのレイは向きの長さまでを調べるため、長さ1に直してから距離を掛ける
		const JPH::RRayCast ray(ToJoltVector(start), ToJoltVector(direction / directionLength * maxDistance));
		JPH::RayCastResult hit;
		const bool isHit = m_impl->physicsSystem.GetNarrowPhaseQuery().CastRay(
			ray,
			hit,
			m_impl->physicsSystem.GetDefaultBroadPhaseLayerFilter(layer),
			m_impl->physicsSystem.GetDefaultLayerFilter(layer)
		);
		if (isHit == false) return false;

		const JPH::RVec3 position = ray.GetPointOnRay(hit.mFraction);
		// レイの結果には面の向きがないため、本体を引いて形から出す
		const JPH::BodyLockRead lock(m_impl->physicsSystem.GetBodyLockInterface(), hit.mBodyID);
		result.distance = hit.mFraction * maxDistance;
		result.position = ToVector3(position);
		result.normal = ToVector3(lock.GetBody().GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, position));
		result.body = BodyId{ hit.mBodyID.GetIndexAndSequenceNumber() };
		return true;
	}


	bool PhysicsWorld::RaycastBetween(const core::Vector3& start, const core::Vector3& end, std::uint8_t layer, RaycastResult& result) const
	{
		const core::Vector3 offset = end - start;
		return Raycast(start, offset, core::Length(offset), layer, result);
	}


	int PhysicsWorld::StepFixed(float deltaTime)
	{
		m_accumulator += deltaTime;

		int stepCount = 0;
		while (m_accumulator >= FIXED_STEP_SECONDS && stepCount < MAX_STEPS_PER_FRAME) {
			m_impl->physicsSystem.Update(FIXED_STEP_SECONDS, 1, &m_impl->temporaryAllocator, &m_impl->jobSystem);
			m_accumulator -= FIXED_STEP_SECONDS;
			++stepCount;
		}

		// 上限で進めきれなかったぶんは捨てる。
		// 持ち越すと次のフレームも上限まで進み、重いフレームが続いてしまうため。
		if (m_accumulator >= FIXED_STEP_SECONDS) {
			m_accumulator = 0.0f;
		}
		return stepCount;
	}
} // namespace fangEngine::physics
