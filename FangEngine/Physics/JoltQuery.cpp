/**
 * @file JoltQuery.cpp
 * @brief Joltのレイ・スイープ・重なりを呼ぶ関数の実装。
 */
#include "JoltQuery.h"
#include "Physics/PhysicsWorldImpl.h"
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/ShapeCast.h>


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
				// 1つのボディの中では一番近い結果だけを残すため打ち切りの値を縮めていき、次のボディの前に元へ戻す。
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
		// Joltはスイープで当たった位置を渡した基準点との差で返すので、コライダーのスイープ開始位置を基準にする。
		const JPH::RVec3 baseOffset = start.GetTranslation();
		JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> collector;
		physicsSystem.GetNarrowPhaseQuery().CastShape(shapeCast, JPH::ShapeCastSettings(), baseOffset, collector, filter.broadPhaseLayerFilter, filter.objectLayerFilter, filter.bodyFilter);
		if (collector.HadHit() == false) return std::nullopt;

		const JPH::ShapeCastResult& hit = collector.mHit;
		const JPH::BodyLockRead lock(physicsSystem.GetBodyLockInterface(), hit.mBodyID2);
		HitResult result;
		result.distance = hit.mFraction * movement.Length();
		result.position = ToVector3(baseOffset + hit.mContactPointOn2);
		// Joltのめり込みの向きはスイープしたコライダーから相手へ向くので、裏返して相手から離れる向きにする（面なら面の法線と同じ、角や辺では違う）。
		result.normal = ToVector3(-hit.mPenetrationAxis.Normalized());
		result.body = BodyId{ hit.mBodyID2.GetIndexAndSequenceNumber() };
		result.owner = ToOwner(lock.GetBody().GetUserData());
		return result;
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
