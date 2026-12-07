/**
 * @file SeparatingAxis.cpp
 * @brief 分離軸の実装
 */
#include "SeparatingAxis.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include "Physics/Collision/NearestPoint.h"


namespace fangEngine::physics
{
	namespace
	{
		// 面の法線3+3と、辺の外積3×3
		constexpr int MAX_AXES           = 15;
		constexpr int MAX_CLIPPED_POINTS = MAX_CONVEX_POINTS * 2;

		// 外積の長さの2乗が、2本の長さの2乗の積のこの倍以下なら平行とみなす(約0.06度)
		constexpr float PARALLEL_TOLERANCE = 1.0e-6f;


		struct Interval
		{
			float minimum = 0.0f;
			float maximum = 0.0f;
		};


		struct AxisList
		{
			std::array<core::Vector3, MAX_AXES> axes{};
			int                                 count = 0;
		};


		// 形のうち、ある向きにいちばん出ている部分。頂点が1つなら頂点、2つなら辺、3つ以上なら面
		struct Feature
		{
			std::array<core::Vector3, MAX_CONVEX_POINTS> points{};
			int                                          count = 0;
		};


		// 法線に垂直な平面に落とした点の並び
		struct Polygon
		{
			std::array<core::Vector2, MAX_CLIPPED_POINTS> points{};
			int                                           count = 0;
		};


		// 法線に垂直な2本の向き。u × w = 法線
		struct PlaneBasis
		{
			core::Vector3 u{};
			core::Vector3 w{};
		};


		bool IsParallel(const core::Vector3& a, const core::Vector3& b)
		{
			return core::LengthSquared(core::Cross(a, b)) <= PARALLEL_TOLERANCE * core::LengthSquared(a) * core::LengthSquared(b);
		}


		// 軸は長さ1にそろえる。重なりの深さを軸どうしで比べるため
		AxisList CollectAxes(const ConvexShape& shapeA, const ConvexShape& shapeB)
		{
			AxisList list;
			const auto add = [&](const core::Vector3& axis) {
				assert(list.count < MAX_AXES);
				list.axes[list.count++] = core::Normalize(axis);
			};

			for (const core::Vector3& normal : shapeA.faceNormals) add(normal);
			for (const core::Vector3& normal : shapeB.faceNormals) add(normal);
			for (const core::Vector3& edgeA : shapeA.edgeDirections) {
				for (const core::Vector3& edgeB : shapeB.edgeDirections) {
					// 平行な辺の外積は0になり、向きが決まらない
					if (IsParallel(edgeA, edgeB)) continue;
					add(core::Cross(edgeA, edgeB));
				}
			}
			return list;
		}


		Interval Project(std::span<const core::Vector3> points, const core::Vector3& axis)
		{
			Interval interval{ std::numeric_limits<float>::max(), std::numeric_limits<float>::lowest() };
			for (const core::Vector3& point : points) {
				const float value = core::Dot(point, axis);
				interval.minimum = std::min(interval.minimum, value);
				interval.maximum = std::max(interval.maximum, value);
			}
			return interval;
		}


		// 両方の射影が同じ1点に潰れる軸(同じ平面の三角形の法線)は、どちらへ押し出すかが決まらない
		bool IsSamePoint(const Interval& a, const Interval& b)
		{
			return a.maximum - a.minimum <= CONTACT_TOLERANCE
				&& b.maximum - b.minimum <= CONTACT_TOLERANCE
				&& std::abs(a.minimum - b.minimum) <= CONTACT_TOLERANCE;
		}


		Feature FindSupportFeature(std::span<const core::Vector3> points, const core::Vector3& offset, const core::Vector3& direction)
		{
			float farthest = std::numeric_limits<float>::lowest();
			for (const core::Vector3& point : points) {
				farthest = std::max(farthest, core::Dot(point, direction));
			}

			Feature feature;
			for (const core::Vector3& point : points) {
				if (core::Dot(point, direction) < farthest - CONTACT_TOLERANCE) continue;
				feature.points[feature.count++] = point + offset;
			}
			return feature;
		}


		float AverageHeight(const Feature& feature, const core::Vector3& normal)
		{
			float sum = 0.0f;
			for (int index = 0; index < feature.count; ++index) {
				sum += core::Dot(feature.points[index], normal);
			}
			return sum / static_cast<float>(feature.count);
		}


		PlaneBasis MakePlaneBasis(const core::Vector3& normal)
		{
			// 法線と平行に近い向きとの外積は短くなるので、離れているほうを使う
			const core::Vector3 reference = std::abs(normal.x) < 0.9f ? core::Vector3::RIGHT : core::Vector3::UP;
			const core::Vector3 u = core::Normalize(core::Cross(reference, normal));
			return PlaneBasis{ u, core::Cross(normal, u) };
		}


		float Cross2D(const core::Vector2& a, const core::Vector2& b)
		{
			return a.x * b.y - a.y * b.x;
		}


		Polygon ToPolygon(const Feature& feature, const PlaneBasis& basis)
		{
			Polygon polygon;
			core::Vector2 centroid = core::Vector2::ZERO;
			for (int index = 0; index < feature.count; ++index) {
				const core::Vector2 point{ core::Dot(feature.points[index], basis.u), core::Dot(feature.points[index], basis.w) };
				polygon.points[polygon.count++] = point;
				centroid += point;
			}
			if (polygon.count < 3) return polygon;

			// 集めた頂点は周回の順に並んでいない。
			// 重心のまわりの角度で並べ直し、反時計回りにそろえる。
			centroid /= static_cast<float>(polygon.count);
			const auto angle = [&](const core::Vector2& point) {
				return std::atan2(point.y - centroid.y, point.x - centroid.x);
			};
			std::sort(polygon.points.begin(), polygon.points.begin() + polygon.count, [&](const core::Vector2& a, const core::Vector2& b) {
				return angle(a) < angle(b);
			});
			return polygon;
		}


		// 線分のうち、反時計回りの多角形の内側に残る部分。残らなければ空
		Polygon ClipSegment(const Polygon& segment, const Polygon& polygon)
		{
			const core::Vector2 start = segment.points[0];
			const core::Vector2 direction = segment.points[1] - start;
			float startRate = 0.0f;
			float endRate = 1.0f;
			for (int index = 0; index < polygon.count; ++index) {
				const core::Vector2& edgeStart = polygon.points[index];
				const core::Vector2 edge = polygon.points[(index + 1) % polygon.count] - edgeStart;

				// 辺の左が内側。線分の上では、内側への出方がstartSide + change × 割合で変わる
				const float startSide = Cross2D(edge, start - edgeStart);
				const float change = Cross2D(edge, direction);
				if (change == 0.0f) {
					if (startSide < 0.0f) return Polygon{};
					continue;
				}

				const float rate = -startSide / change;
				if (change > 0.0f) {
					startRate = std::max(startRate, rate);
				}
				else {
					endRate = std::min(endRate, rate);
				}
				if (startRate > endRate) return Polygon{};
			}

			Polygon clipped;
			clipped.points[0] = start + direction * startRate;
			clipped.points[1] = start + direction * endRate;
			clipped.count = 2;
			return clipped;
		}


		// Sutherland–Hodgman。subjectを、反時計回りのclipの辺で1本ずつ切る
		Polygon ClipPolygon(const Polygon& subject, const Polygon& clip)
		{
			Polygon result = subject;
			for (int edgeIndex = 0; edgeIndex < clip.count && result.count > 0; ++edgeIndex) {
				const core::Vector2& edgeStart = clip.points[edgeIndex];
				const core::Vector2 edge = clip.points[(edgeIndex + 1) % clip.count] - edgeStart;

				const Polygon input = result;
				result.count = 0;
				const auto add = [&](const core::Vector2& point) {
					assert(result.count < MAX_CLIPPED_POINTS);
					result.points[result.count++] = point;
				};

				for (int index = 0; index < input.count; ++index) {
					const core::Vector2& current = input.points[index];
					const core::Vector2& previous = input.points[(index + input.count - 1) % input.count];
					const float currentSide = Cross2D(edge, current - edgeStart);
					const float previousSide = Cross2D(edge, previous - edgeStart);

					// 辺をまたいだら、またいだ点を足す
					if ((currentSide >= 0.0f) != (previousSide >= 0.0f)) {
						add(previous + (current - previous) * (previousSide / (previousSide - currentSide)));
					}
					if (currentSide >= 0.0f) add(current);
				}
			}
			return result;
		}


		// 辺と辺。平行なら、辺の向きで見た2本の区間が重なる所の中点
		bool FindEdgesContact(const Feature& edgeA, const Feature& edgeB, core::Vector3& contact)
		{
			const core::Vector3 directionA = edgeA.points[1] - edgeA.points[0];
			const core::Vector3 directionB = edgeB.points[1] - edgeB.points[0];
			if (IsParallel(directionA, directionB) == false) {
				const NearestPoints nearest = FindNearestPointsBetweenSegments(edgeA.points[0], edgeA.points[1], edgeB.points[0], edgeB.points[1]);
				contact = (nearest.pointA + nearest.pointB) * 0.5f;
				return true;
			}

			const core::Vector3 along = core::Normalize(directionA);
			const float startA = core::Dot(edgeA.points[0], along);
			const float endA = core::Dot(edgeA.points[1], along);
			const float startB = core::Dot(edgeB.points[0], along);
			const float endB = core::Dot(edgeB.points[1], along);
			const float lower = std::max(std::min(startA, endA), std::min(startB, endB));
			const float upper = std::min(std::max(startA, endA), std::max(startB, endB));
			if (lower > upper) return false;

			const float middle = (lower + upper) * 0.5f;
			const core::Vector3 onA = edgeA.points[0] + along * (middle - startA);
			const core::Vector3 onB = edgeB.points[0] + along * (middle - startB);
			contact = (onA + onB) * 0.5f;
			return true;
		}


		// 切り抜きが誤差で空になったときに使う。
		// 面の頂点は周回の順に並んでいないので、頂点の全部の組を線分として調べる。
		core::Vector3 FindNearestMiddle(const Feature& featureA, const Feature& featureB)
		{
			float nearestDistanceSquared = std::numeric_limits<float>::max();
			core::Vector3 middle{};
			for (int startA = 0; startA < featureA.count; ++startA) {
				for (int endA = startA; endA < featureA.count; ++endA) {
					for (int startB = 0; startB < featureB.count; ++startB) {
						for (int endB = startB; endB < featureB.count; ++endB) {
							const NearestPoints nearest = FindNearestPointsBetweenSegments(featureA.points[startA], featureA.points[endA], featureB.points[startB], featureB.points[endB]);
							const float distanceSquared = core::LengthSquared(nearest.pointB - nearest.pointA);
							if (distanceSquared >= nearestDistanceSquared) continue;
							nearestDistanceSquared = distanceSquared;
							middle = (nearest.pointA + nearest.pointB) * 0.5f;
						}
					}
				}
			}
			return middle;
		}


		/**
		 * @details 両方の形の、法線の向きで向き合う部分(頂点・辺・面)を集め、その2つが重なる所の中ほどを返す。
		 * 当たった軸が面の法線か辺の外積かでは決めない。辺の外積で当たっても、その2辺が触れているとは限らないため。
		 */
		core::Vector3 FindContactPoint(const ConvexShape& moving, const core::Vector3& offset, const ConvexShape& target, const core::Vector3& normal)
		{
			const Feature movingFeature = FindSupportFeature(moving.points, offset, -normal);
			const Feature targetFeature = FindSupportFeature(target.points, core::Vector3::ZERO, normal);

			if (movingFeature.count == 2 && targetFeature.count == 2) {
				core::Vector3 contact;
				if (FindEdgesContact(movingFeature, targetFeature, contact)) return contact;
				return FindNearestMiddle(movingFeature, targetFeature);
			}

			// 法線に垂直な平面に落として重なる所を出す
			const PlaneBasis basis = MakePlaneBasis(normal);
			const Polygon movingPolygon = ToPolygon(movingFeature, basis);
			const Polygon targetPolygon = ToPolygon(targetFeature, basis);
			Polygon overlap;
			if (movingPolygon.count == 1) {
				overlap = movingPolygon;
			}
			else if (targetPolygon.count == 1) {
				overlap = targetPolygon;
			}
			else if (movingPolygon.count == 2) {
				overlap = ClipSegment(movingPolygon, targetPolygon);
			}
			else if (targetPolygon.count == 2) {
				overlap = ClipSegment(targetPolygon, movingPolygon);
			}
			else {
				overlap = ClipPolygon(movingPolygon, targetPolygon);
			}
			if (overlap.count == 0) return FindNearestMiddle(movingFeature, targetFeature);

			// 平面の上の平均を、2つの部分の高さの中間へ戻す。
			// 触れていれば2つは同じ高さ。始めから重なっていれば間を取る。
			core::Vector2 average = core::Vector2::ZERO;
			for (int index = 0; index < overlap.count; ++index) {
				average += overlap.points[index];
			}
			average /= static_cast<float>(overlap.count);
			const float height = (AverageHeight(movingFeature, normal) + AverageHeight(targetFeature, normal)) * 0.5f;
			return basis.u * average.x + basis.w * average.y + normal * height;
		}
	}


	ConvexBox MakeConvexBox(const WorldBox& box)
	{
		const core::Vector3 halfX = box.axisX * box.halfSize.x;
		const core::Vector3 halfY = box.axisY * box.halfSize.y;
		const core::Vector3 halfZ = box.axisZ * box.halfSize.z;

		ConvexBox convex;
		convex.axes = { box.axisX, box.axisY, box.axisZ };
		int index = 0;
		for (const float signX : { -1.0f, 1.0f }) {
			for (const float signY : { -1.0f, 1.0f }) {
				for (const float signZ : { -1.0f, 1.0f }) {
					convex.corners[index++] = box.center + halfX * signX + halfY * signY + halfZ * signZ;
				}
			}
		}
		return convex;
	}


	bool OverlapConvex(const ConvexShape& shapeA, const ConvexShape& shapeB)
	{
		const AxisList list = CollectAxes(shapeA, shapeB);
		for (int index = 0; index < list.count; ++index) {
			const Interval intervalA = Project(shapeA.points, list.axes[index]);
			const Interval intervalB = Project(shapeB.points, list.axes[index]);
			if (intervalA.maximum < intervalB.minimum || intervalB.maximum < intervalA.minimum) return false;
		}
		return true;
	}


	bool SweepConvex(const ConvexShape& moving, const core::Vector3& displacement, const ConvexShape& target, SweepHit& hit)
	{
		assert(moving.points.size() <= MAX_CONVEX_POINTS && target.points.size() <= MAX_CONVEX_POINTS);

		struct AxisDepth
		{
			float         depth = 0.0f;
			core::Vector3 normal{}; // 相手 ➡ 動く側
		};
		std::array<AxisDepth, MAX_AXES> depths{};
		int depthCount = 0;

		// どの軸でも射影が重なっている割合の範囲
		float enterRatio = std::numeric_limits<float>::lowest();
		float exitRatio = std::numeric_limits<float>::max();
		core::Vector3 enterNormal{};

		const AxisList list = CollectAxes(moving, target);
		for (int index = 0; index < list.count; ++index) {
			const core::Vector3& axis = list.axes[index];
			const Interval movingInterval = Project(moving.points, axis);
			const Interval targetInterval = Project(target.points, axis);
			if (IsSamePoint(movingInterval, targetInterval)) continue;

			// 動く側が軸の+側から重なるときと、−側から重なるときの深さ。浅いほうへ押し出せばよい。
			// 共通部分の長さで出すと、薄い形が相手の内側にあるとき深さが薄さと同じになり、当たりを外す。
			const float depthFromPlusSide = targetInterval.maximum - movingInterval.minimum;
			const float depthFromMinusSide = movingInterval.maximum - targetInterval.minimum;
			const bool isOnPlusSide = depthFromPlusSide < depthFromMinusSide;
			const AxisDepth axisDepth{ isOnPlusSide ? depthFromPlusSide : depthFromMinusSide, isOnPlusSide ? axis : -axis };
			depths[depthCount++] = axisDepth;

			// 離れている軸と触れているだけの軸は、近づかなければこの先も重ならない。
			// 床に載った箱を横へ動かすとき、床に当たらないため。
			const float approachSpeed = -core::Dot(displacement, axisDepth.normal);
			if (axisDepth.depth <= CONTACT_TOLERANCE && approachSpeed <= 0.0f) return false;

			// 軸に沿って動かなければ、ずっと重なったまま
			const float speed = core::Dot(displacement, axis);
			if (speed == 0.0f) continue;

			float enter = (targetInterval.minimum - movingInterval.maximum) / speed;
			float exit = (targetInterval.maximum - movingInterval.minimum) / speed;
			if (enter > exit) std::swap(enter, exit);
			if (enter > enterRatio) {
				enterRatio = enter;
				enterNormal = axisDepth.normal;
			}
			exitRatio = std::min(exitRatio, exit);
		}
		if (depthCount == 0 || enterRatio > exitRatio || enterRatio > 1.0f) return false;

		if (enterRatio > 0.0f) {
			hit = SweepHit{ enterRatio, FindContactPoint(moving, displacement * enterRatio, target, enterNormal), enterNormal };
			return true;
		}

		// 始めから重なっているか触れている。いちばん浅い軸を法線にする。
		int shallowest = 0;
		for (int index = 1; index < depthCount; ++index) {
			if (depths[index].depth < depths[shallowest].depth) shallowest = index;
		}

		// 同じ深さの軸が並ぶときは、そのどれにも近づくときだけ当たりにする。
		// 角の線だけで触れた箱を、どちらの面に沿って動かしても当たりにしないため。
		for (int index = 0; index < depthCount; ++index) {
			if (depths[shallowest].depth + CONTACT_TOLERANCE < depths[index].depth) continue;
			if (core::Dot(displacement, depths[index].normal) >= 0.0f) return false;
		}

		const core::Vector3& normal = depths[shallowest].normal;
		hit = SweepHit{ 0.0f, FindContactPoint(moving, core::Vector3::ZERO, target, normal), normal };
		return true;
	}
} // namespace fangEngine::physics
