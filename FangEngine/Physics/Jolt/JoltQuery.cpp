/**
 * @file JoltQuery.cpp
 * @brief Joltのレイ・スイープ・重なりを呼ぶ関数の実装。
 */
#include "JoltQuery.h"

#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/ShapeCast.h>

#include "Physics/Jolt/PhysicsWorldImpl.h"


namespace fangEngine::physics
{
	namespace
	{
		// ボディごとに結果を1つに絞り、呼ぶ側の配列へ書くコレクター。
		// 手順はJoltのボディごとに一番近い結果を集めるコレクターと同じで、Joltの配列に溜めずに直接書く。
		template <class CollectorType, class ToHitResultType>
		class PerBodyCollector : public CollectorType
		{
		public:
			using ResultType = typename CollectorType::ResultType;

			PerBodyCollector(std::span<HitResult> results, ToHitResultType toHitResult)
				: m_results(results)
				, m_toHitResult(toHitResult)
			{
			}

			void OnBody(const JPH::Body& body) override
			{
				// 1つのボディの中では一番よい結果（スイープは一番手前、重なりは一番深い）だけを残すため打ち切りの値を縮めていき、次のボディの前に元へ戻す。
				m_previousEarlyOutFraction = CollectorType::GetEarlyOutFraction();
				m_owner = ToOwner(body.GetUserData());
			}

			void AddHit(const ResultType& result) override
			{
				const float earlyOutFraction = result.GetEarlyOutFraction();
				if (m_hadHit && earlyOutFraction >= CollectorType::GetEarlyOutFraction()) return;

				CollectorType::UpdateEarlyOutFraction(earlyOutFraction);
				m_hit = result;
				m_hadHit = true;
			}

			void OnBodyEnd() override
			{
				if (m_hadHit == false) return;
				m_hadHit = false;

				HitResult& hitResult = m_results[m_count];
				hitResult = m_toHitResult(m_hit);
				hitResult.owner = m_owner;
				++m_count;

				if (m_count == m_results.size()) {
					CollectorType::ForceEarlyOut();
					return;
				}
				CollectorType::ResetEarlyOutFraction(m_previousEarlyOutFraction);
			}

			int GetCount() const { return static_cast<int>(m_count); }


		private:
			std::span<HitResult>     m_results;
			ToHitResultType          m_toHitResult;
			ResultType               m_hit;
			gameObject::IGameObject* m_owner                    = nullptr;
			float                    m_previousEarlyOutFraction = 0.0f;
			size_t                   m_count                    = 0;
			bool                     m_hadHit                   = false;
		};


		// Joltはスイープで当たった位置を渡した基準点との差で返すため、スイープの開始位置を基準にして足し戻す。
		HitResult ToHitResult(const JPH::ShapeCastResult& hit, JPH::RVec3Arg baseOffset, float movementLength)
		{
			HitResult result;
			result.distance = hit.mFraction * movementLength;
			result.position = ToVector3(baseOffset + hit.mContactPointOn2);
			// Joltのめり込みの向きはスイープしたコライダーから相手へ向くので、裏返して相手から離れる向きにする（面なら面の法線と同じ、角や辺では違う）。
			result.normal = ToVector3(-hit.mPenetrationAxis.Normalized());
			result.body = BodyId{ hit.mBodyID2.GetIndexAndSequenceNumber() };
			return result;
		}
	} // namespace


	QueryFilter::QueryFilter(const JPH::PhysicsSystem& physicsSystem, std::uint8_t layer, BodyId ignoredBody)
		: broadPhaseLayerFilter(physicsSystem.GetDefaultBroadPhaseLayerFilter(layer))
		, objectLayerFilter(physicsSystem.GetDefaultLayerFilter(layer))
		, bodyFilter(ToJoltBodyId(ignoredBody))
	{
	}


	std::optional<HitResult> RaycastNearest(const JPH::PhysicsSystem& physicsSystem, JPH::Vec3Arg start, JPH::Vec3Arg movement, const QueryFilter& filter)
	{
		const JPH::RRayCast ray(start, movement);

		JPH::RayCastResult hit;
		const bool isHit = physicsSystem.GetNarrowPhaseQuery().CastRay(ray, hit, filter.broadPhaseLayerFilter, filter.objectLayerFilter, filter.bodyFilter);
		if (isHit == false) return std::nullopt;

		const JPH::RVec3 position = ray.GetPointOnRay(hit.mFraction);
		// レイの結果には面の向きがないため、ボディを引いて形から出す。
		const JPH::BodyLockRead lock(physicsSystem.GetBodyLockInterface(), hit.mBodyID);
		HitResult result;
		result.distance = hit.mFraction * movement.Length();
		result.position = ToVector3(position);
		result.normal = ToVector3(lock.GetBody().GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, position));
		result.body = BodyId{ hit.mBodyID.GetIndexAndSequenceNumber() };
		result.owner = ToOwner(lock.GetBody().GetUserData());
		return result;
	}


	std::optional<HitResult> SweepNearest(const JPH::PhysicsSystem& physicsSystem, const JPH::Shape& shape, JPH::RMat44Arg start, JPH::Vec3Arg movement, const QueryFilter& filter)
	{
		const JPH::RShapeCast shapeCast = JPH::RShapeCast::sFromWorldTransform(&shape, JPH::Vec3::sOne(), start, movement);
		const JPH::RVec3 baseOffset = start.GetTranslation();
		JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> collector;
		physicsSystem.GetNarrowPhaseQuery().CastShape(shapeCast, JPH::ShapeCastSettings(), baseOffset, collector, filter.broadPhaseLayerFilter, filter.objectLayerFilter, filter.bodyFilter);
		if (collector.HadHit() == false) return std::nullopt;

		const JPH::BodyLockRead lock(physicsSystem.GetBodyLockInterface(), collector.mHit.mBodyID2);
		HitResult result = ToHitResult(collector.mHit, baseOffset, movement.Length());
		result.owner = ToOwner(lock.GetBody().GetUserData());
		return result;
	}


	int SweepAll(const JPH::PhysicsSystem& physicsSystem, const JPH::Shape& shape, JPH::RMat44Arg start, JPH::Vec3Arg movement, const QueryFilter& filter, std::span<HitResult> results)
	{
		if (results.empty()) return 0;

		const JPH::RShapeCast shapeCast = JPH::RShapeCast::sFromWorldTransform(&shape, JPH::Vec3::sOne(), start, movement);
		const JPH::RVec3 baseOffset = start.GetTranslation();
		const float movementLength = movement.Length();
		const auto toHitResult = [baseOffset, movementLength](const JPH::ShapeCastResult& hit) { return ToHitResult(hit, baseOffset, movementLength); };
		PerBodyCollector<JPH::CastShapeCollector, decltype(toHitResult)> collector(results, toHitResult);
		physicsSystem.GetNarrowPhaseQuery().CastShape(shapeCast, JPH::ShapeCastSettings(), baseOffset, collector, filter.broadPhaseLayerFilter, filter.objectLayerFilter, filter.bodyFilter);
		return collector.GetCount();
	}


	int OverlapAll(const JPH::PhysicsSystem& physicsSystem, const JPH::Shape& shape, JPH::RMat44Arg transform, const QueryFilter& filter, std::span<HitResult> results)
	{
		if (results.empty()) return 0;

		const JPH::RVec3 baseOffset = transform.GetTranslation();
		const auto toHitResult = [baseOffset](const JPH::CollideShapeResult& hit) {
			HitResult result;
			result.position = ToVector3(baseOffset + hit.mContactPointOn2);
			result.normal = ToVector3(-hit.mPenetrationAxis.Normalized());
			result.body = BodyId{ hit.mBodyID2.GetIndexAndSequenceNumber() };
			return result;
		};
		PerBodyCollector<JPH::CollideShapeCollector, decltype(toHitResult)> collector(results, toHitResult);
		physicsSystem.GetNarrowPhaseQuery().CollideShape(&shape, JPH::Vec3::sOne(), transform, JPH::CollideShapeSettings(), baseOffset, collector, filter.broadPhaseLayerFilter, filter.objectLayerFilter, filter.bodyFilter);
		return collector.GetCount();
	}
} // namespace fangEngine::physics
