/**
 * @file NearestPoint.cpp
 * @brief 2つの形のいちばん近い点を求める部品の実装
 * @details 式はEricson「Real-Time Collision Detection」の5.1.2(点と線分)、5.1.4(点と箱)、5.1.5(点と三角形)、5.1.9(線分と線分)。
 */
#include "NearestPoint.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include "Core/Math/Math.h"


namespace fangEngine::physics
{
	namespace
	{
		struct Vector3Double
		{
			double x = 0.0;
			double y = 0.0;
			double z = 0.0;
		};

		Vector3Double ToDouble(const core::Vector3& vector) { return Vector3Double{ vector.x, vector.y, vector.z }; }
		core::Vector3 ToFloat(const Vector3Double& vector) { return core::Vector3{ static_cast<float>(vector.x), static_cast<float>(vector.y), static_cast<float>(vector.z) }; }
		Vector3Double operator+(const Vector3Double& a, const Vector3Double& b) { return Vector3Double{ a.x + b.x, a.y + b.y, a.z + b.z }; }
		Vector3Double operator-(const Vector3Double& a, const Vector3Double& b) { return Vector3Double{ a.x - b.x, a.y - b.y, a.z - b.z }; }
		Vector3Double operator*(const Vector3Double& vector, double scale) { return Vector3Double{ vector.x * scale, vector.y * scale, vector.z * scale }; }
		double        Dot(const Vector3Double& a, const Vector3Double& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

		/**
		 * @return 点にいちばん近い、線分の上の割合(0〜1)
		 */
		double ComputeSegmentRate(const Vector3Double& point, const Vector3Double& start, const Vector3Double& direction, double lengthSquared)
		{
			return std::clamp(Dot(point - start, direction) / lengthSquared, 0.0, 1.0);
		}

		/**
		 * @brief 箱の3軸の板(向かい合う2面に挟まれた範囲)で線分を切り詰め、残るかを調べる
		 * @param[out] enterRate 残ったとき、線分が箱に入る割合(0〜1)
		 * @return 線分が箱を貫くか、箱の中にあればtrue
		 */
		bool ClipSegmentToBox(const core::Vector3& segmentStart, const core::Vector3& direction, const WorldBox& box, float& enterRate)
		{
			const core::Vector3 axes[3] = { box.axisX, box.axisY, box.axisZ };
			const float halfSize[3] = { box.halfSize.x, box.halfSize.y, box.halfSize.z };

			enterRate = 0.0f;
			float exitRate = 1.0f;
			for (int axis = 0; axis < 3; ++axis) {
				const float start = core::Dot(segmentStart - box.center, axes[axis]);
				const float speed = core::Dot(direction, axes[axis]);

				if (std::abs(speed) < core::NEARLY_EQUAL_TOLERANCE) {
					// 板と平行。板の外にあれば交わらない
					if (start < -halfSize[axis] || start > halfSize[axis]) return false;
					continue;
				}

				float rateA = (-halfSize[axis] - start) / speed;
				float rateB = (halfSize[axis] - start) / speed;
				if (rateA > rateB) std::swap(rateA, rateB);
				enterRate = std::fmax(enterRate, rateA);
				exitRate = std::fmin(exitRate, rateB);
				if (enterRate > exitRate) return false;
			}
			return true;
		}

		/**
		 * @brief 線分が三角形を貫く点を求める
		 * @return 貫けばtrue。三角形の面と平行な線分や、潰れた三角形はfalse
		 */
		bool IntersectSegmentWithTriangle(const core::Vector3& segmentStart, const core::Vector3& segmentEnd, const WorldTriangle& triangle, core::Vector3& intersection)
		{
			const core::Vector3 normal = core::Cross(triangle.pointB - triangle.pointA, triangle.pointC - triangle.pointA);
			const float startHeight = core::Dot(segmentStart - triangle.pointA, normal);
			const float endHeight = core::Dot(segmentEnd - triangle.pointA, normal);
			// 両端が面の同じ側にある。面と平行なときと、法線が0の潰れた三角形もここで抜ける
			if (startHeight * endHeight > 0.0f || startHeight == endHeight) return false;

			intersection = segmentStart + (segmentEnd - segmentStart) * (startHeight / (startHeight - endHeight));

			// 3辺のどれから見ても、内側(法線の向きに回る側)にあれば三角形の中
			const core::Vector3 points[3] = { triangle.pointA, triangle.pointB, triangle.pointC };
			for (int i = 0; i < 3; ++i) {
				const core::Vector3& edgeStart = points[i];
				const core::Vector3& edgeEnd = points[(i + 1) % 3];
				if (core::Dot(core::Cross(edgeEnd - edgeStart, intersection - edgeStart), normal) < 0.0f) return false;
			}
			return true;
		}
	}


	core::Vector3 FindNearestPointOnSegment(const core::Vector3& point, const core::Vector3& segmentStart, const core::Vector3& segmentEnd)
	{
		const core::Vector3 direction = segmentEnd - segmentStart;
		const float lengthSquared = core::LengthSquared(direction);
		// 長さ0の線分は点として扱う
		if (lengthSquared < core::NEARLY_EQUAL_TOLERANCE * core::NEARLY_EQUAL_TOLERANCE) return segmentStart;

		const float rate = core::Saturate(core::Dot(point - segmentStart, direction) / lengthSquared);
		return segmentStart + direction * rate;
	}


	core::Vector3 FindNearestPointOnBox(const core::Vector3& point, const WorldBox& box)
	{
		// 箱の3軸へ射影し、halfSizeの範囲に収めてから世界へ戻す
		const core::Vector3 offset = point - box.center;
		const float x = core::Clamp(core::Dot(offset, box.axisX), -box.halfSize.x, box.halfSize.x);
		const float y = core::Clamp(core::Dot(offset, box.axisY), -box.halfSize.y, box.halfSize.y);
		const float z = core::Clamp(core::Dot(offset, box.axisZ), -box.halfSize.z, box.halfSize.z);
		return box.center + box.axisX * x + box.axisY * y + box.axisZ * z;
	}


	core::Vector3 FindNearestPointOnTriangle(const core::Vector3& point, const WorldTriangle& triangle)
	{
		// 点がどの頂点・辺・面の領域にあるかを、辺の向きとの内積で順に調べる
		const core::Vector3& a = triangle.pointA;
		const core::Vector3& b = triangle.pointB;
		const core::Vector3& c = triangle.pointC;
		const core::Vector3 ab = b - a;
		const core::Vector3 ac = c - a;

		const core::Vector3 ap = point - a;
		const float d1 = core::Dot(ab, ap);
		const float d2 = core::Dot(ac, ap);
		if (d1 <= 0.0f && d2 <= 0.0f) return a;

		const core::Vector3 bp = point - b;
		const float d3 = core::Dot(ab, bp);
		const float d4 = core::Dot(ac, bp);
		if (d3 >= 0.0f && d4 <= d3) return b;

		const float vc = d1 * d4 - d3 * d2;
		if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) return a + ab * (d1 / (d1 - d3));

		const core::Vector3 cp = point - c;
		const float d5 = core::Dot(ab, cp);
		const float d6 = core::Dot(ac, cp);
		if (d6 >= 0.0f && d5 <= d6) return c;

		const float vb = d5 * d2 - d1 * d6;
		if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) return a + ac * (d2 / (d2 - d6));

		const float va = d3 * d6 - d5 * d4;
		if (va <= 0.0f && d4 - d3 >= 0.0f && d5 - d6 >= 0.0f) return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));

		// 潰れた三角形は面がないので、辺の上の最近点を取る
		const float areaSquared = va + vb + vc;
		if (areaSquared <= 0.0f) {
			core::Vector3 nearest = FindNearestPointOnSegment(point, a, b);
			for (const core::Vector3& candidate : { FindNearestPointOnSegment(point, b, c), FindNearestPointOnSegment(point, c, a) }) {
				if (core::LengthSquared(candidate - point) < core::LengthSquared(nearest - point)) nearest = candidate;
			}
			return nearest;
		}

		return a + ab * (vb / areaSquared) + ac * (vc / areaSquared);
	}


	NearestPoints FindNearestPointsBetweenSegments(const core::Vector3& startA, const core::Vector3& endA, const core::Vector3& startB, const core::Vector3& endB)
	{
		// floatの内積では、平行に近い線分の分母a·e − b²が0に丸まるため、doubleで計算する
		const Vector3Double pointA = ToDouble(startA);
		const Vector3Double pointB = ToDouble(startB);
		const Vector3Double directionA = ToDouble(endA) - pointA;
		const Vector3Double directionB = ToDouble(endB) - pointB;
		const Vector3Double offset = pointA - pointB;
		const double a = Dot(directionA, directionA);
		const double e = Dot(directionB, directionB);
		const double f = Dot(directionB, offset);

		// 長さ0の線分は点として扱う
		const double zeroLengthSquared = static_cast<double>(core::NEARLY_EQUAL_TOLERANCE) * core::NEARLY_EQUAL_TOLERANCE;

		// s、tは、それぞれ線分A、Bの上の割合(0〜1)
		double s = 0.0;
		double t = 0.0;
		if (a < zeroLengthSquared && e < zeroLengthSquared) {
			// 両方とも点
		}
		else if (a < zeroLengthSquared) {
			t = std::clamp(f / e, 0.0, 1.0);
		}
		else {
			const double c = Dot(directionA, offset);
			if (e < zeroLengthSquared) {
				s = std::clamp(-c / a, 0.0, 1.0);
			}
			else {
				const double b = Dot(directionA, directionB);
				const double denominator = a * e - b * b;

				if (denominator < a * e * 1e-12) {
					// 平行。端点4つから相手の線分への最近点のうち、いちばん近い組を取る
					const double candidateRates[4][2] = {
						{ 0.0, ComputeSegmentRate(pointA, pointB, directionB, e) },
						{ 1.0, ComputeSegmentRate(pointA + directionA, pointB, directionB, e) },
						{ ComputeSegmentRate(pointB, pointA, directionA, a), 0.0 },
						{ ComputeSegmentRate(pointB + directionB, pointA, directionA, a), 1.0 },
					};

					double nearestDistanceSquared = std::numeric_limits<double>::infinity();
					for (const auto& rates : candidateRates) {
						const Vector3Double between = (pointA + directionA * rates[0]) - (pointB + directionB * rates[1]);
						const double distanceSquared = Dot(between, between);
						if (distanceSquared < nearestDistanceSquared) {
							nearestDistanceSquared = distanceSquared;
							s = rates[0];
							t = rates[1];
						}
					}
				}
				else {
					// sを[0,1]に収めてからtを出し、tがはみ出したらtを収めてsを出し直す
					s = std::clamp((b * f - c * e) / denominator, 0.0, 1.0);
					t = (b * s + f) / e;
					if (t < 0.0) {
						t = 0.0;
						s = std::clamp(-c / a, 0.0, 1.0);
					}
					else if (t > 1.0) {
						t = 1.0;
						s = std::clamp((b - c) / a, 0.0, 1.0);
					}
				}
			}
		}

		return NearestPoints{ ToFloat(pointA + directionA * s), ToFloat(pointB + directionB * t) };
	}


	NearestPoints FindNearestPointsBetweenSegmentAndBox(const core::Vector3& segmentStart, const core::Vector3& segmentEnd, const WorldBox& box)
	{
		const core::Vector3 axes[3] = { box.axisX, box.axisY, box.axisZ };
		const float halfSize[3] = { box.halfSize.x, box.halfSize.y, box.halfSize.z };
		const core::Vector3 direction = segmentEnd - segmentStart;

		// 貫くか箱の中にあれば、箱に入る点を両方の点にする(距離0)
		float enterRate = 0.0f;
		if (ClipSegmentToBox(segmentStart, direction, box, enterRate)) {
			const core::Vector3 enterPoint = segmentStart + direction * enterRate;
			return NearestPoints{ enterPoint, enterPoint };
		}

		// 貫かないなら、いちばん近い組は線分の端点か箱の辺が関わる。端点2つと辺12本の14候補の最小を取る
		NearestPoints nearest{ segmentStart, FindNearestPointOnBox(segmentStart, box) };
		float nearestDistanceSquared = core::LengthSquared(nearest.pointA - nearest.pointB);

		const auto keepIfNearer = [&](const NearestPoints& candidate) {
			const float distanceSquared = core::LengthSquared(candidate.pointA - candidate.pointB);
			if (distanceSquared < nearestDistanceSquared) {
				nearestDistanceSquared = distanceSquared;
				nearest = candidate;
			}
		};

		keepIfNearer(NearestPoints{ segmentEnd, FindNearestPointOnBox(segmentEnd, box) });

		// 辺は、軸ごとにその軸と平行な4本
		for (int axis = 0; axis < 3; ++axis) {
			const int sideAxisA = (axis + 1) % 3;
			const int sideAxisB = (axis + 2) % 3;
			const core::Vector3 halfLength = axes[axis] * halfSize[axis];
			for (const float signA : { -1.0f, 1.0f }) {
				for (const float signB : { -1.0f, 1.0f }) {
					const core::Vector3 edgeCenter = box.center + axes[sideAxisA] * (halfSize[sideAxisA] * signA) + axes[sideAxisB] * (halfSize[sideAxisB] * signB);
					keepIfNearer(FindNearestPointsBetweenSegments(segmentStart, segmentEnd, edgeCenter - halfLength, edgeCenter + halfLength));
				}
			}
		}

		return nearest;
	}


	NearestPoints FindNearestPointsBetweenSegmentAndTriangle(const core::Vector3& segmentStart, const core::Vector3& segmentEnd, const WorldTriangle& triangle)
	{
		core::Vector3 intersection;
		if (IntersectSegmentWithTriangle(segmentStart, segmentEnd, triangle, intersection)) return NearestPoints{ intersection, intersection };

		// 貫かないなら、箱と同じく端点か辺が関わる。端点2つと辺3本の5候補の最小を取る
		NearestPoints nearest{ segmentStart, FindNearestPointOnTriangle(segmentStart, triangle) };
		float nearestDistanceSquared = core::LengthSquared(nearest.pointA - nearest.pointB);

		const auto keepIfNearer = [&](const NearestPoints& candidate) {
			const float distanceSquared = core::LengthSquared(candidate.pointA - candidate.pointB);
			if (distanceSquared < nearestDistanceSquared) {
				nearestDistanceSquared = distanceSquared;
				nearest = candidate;
			}
		};

		keepIfNearer(NearestPoints{ segmentEnd, FindNearestPointOnTriangle(segmentEnd, triangle) });
		keepIfNearer(FindNearestPointsBetweenSegments(segmentStart, segmentEnd, triangle.pointA, triangle.pointB));
		keepIfNearer(FindNearestPointsBetweenSegments(segmentStart, segmentEnd, triangle.pointB, triangle.pointC));
		keepIfNearer(FindNearestPointsBetweenSegments(segmentStart, segmentEnd, triangle.pointC, triangle.pointA));
		return nearest;
	}
} // namespace fangEngine::physics
