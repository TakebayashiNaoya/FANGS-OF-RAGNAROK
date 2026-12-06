/**
 * @file ClosestPoint.cpp
 * @brief 2つの形のいちばん近い点を求める部品の実装
 * @details 式はEricson「Real-Time Collision Detection」の5.1.2(点と線分)、5.1.4(点と箱)、5.1.9(線分と線分)。
 */
#include "ClosestPoint.h"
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
			const core::Vector3 axes[3]     = { box.axisX, box.axisY, box.axisZ };
			const float         halfSize[3] = { box.halfSize.x, box.halfSize.y, box.halfSize.z };

			enterRate      = 0.0f;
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
				exitRate  = std::fmin(exitRate, rateB);
				if (enterRate > exitRate) return false;
			}
			return true;
		}
	}


	core::Vector3 ClosestPointOnSegment(const core::Vector3& point, const core::Vector3& segmentStart, const core::Vector3& segmentEnd)
	{
		const core::Vector3 direction     = segmentEnd - segmentStart;
		const float         lengthSquared = core::LengthSquared(direction);
		if (lengthSquared < core::NEARLY_EQUAL_TOLERANCE * core::NEARLY_EQUAL_TOLERANCE) return segmentStart;

		const float rate = core::Saturate(core::Dot(point - segmentStart, direction) / lengthSquared);
		return segmentStart + direction * rate;
	}


	core::Vector3 ClosestPointOnBox(const core::Vector3& point, const WorldBox& box)
	{
		// 箱の3軸へ射影し、halfSizeの範囲に収めてから世界へ戻す
		const core::Vector3 offset = point - box.center;
		const float         x      = core::Clamp(core::Dot(offset, box.axisX), -box.halfSize.x, box.halfSize.x);
		const float         y      = core::Clamp(core::Dot(offset, box.axisY), -box.halfSize.y, box.halfSize.y);
		const float         z      = core::Clamp(core::Dot(offset, box.axisZ), -box.halfSize.z, box.halfSize.z);
		return box.center + box.axisX * x + box.axisY * y + box.axisZ * z;
	}


	ClosestPoints ClosestPointsSegmentSegment(const core::Vector3& startA, const core::Vector3& endA, const core::Vector3& startB, const core::Vector3& endB)
	{
		// floatの内積では、平行に近い線分の分母a·e − b²が0に丸まるため、doubleで計算する
		const Vector3Double pointA     = ToDouble(startA);
		const Vector3Double pointB     = ToDouble(startB);
		const Vector3Double directionA = ToDouble(endA) - pointA;
		const Vector3Double directionB = ToDouble(endB) - pointB;
		const Vector3Double offset     = pointA - pointB;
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
				const double b           = Dot(directionA, directionB);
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
						const Vector3Double between         = (pointA + directionA * rates[0]) - (pointB + directionB * rates[1]);
						const double        distanceSquared = Dot(between, between);
						if (distanceSquared < nearestDistanceSquared) {
							nearestDistanceSquared = distanceSquared;
							s                      = rates[0];
							t                      = rates[1];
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

		return ClosestPoints{ ToFloat(pointA + directionA * s), ToFloat(pointB + directionB * t) };
	}


	ClosestPoints ClosestPointsSegmentBox(const core::Vector3& segmentStart, const core::Vector3& segmentEnd, const WorldBox& box)
	{
		const core::Vector3 axes[3]     = { box.axisX, box.axisY, box.axisZ };
		const float         halfSize[3] = { box.halfSize.x, box.halfSize.y, box.halfSize.z };
		const core::Vector3 direction   = segmentEnd - segmentStart;

		float enterRate = 0.0f;
		if (ClipSegmentToBox(segmentStart, direction, box, enterRate)) {
			const core::Vector3 enterPoint = segmentStart + direction * enterRate;
			return ClosestPoints{ enterPoint, enterPoint };
		}

		// 貫かないなら、いちばん近い組は線分の端点か箱の辺が関わる。端点2つと辺12本の14候補の最小を取る
		ClosestPoints nearest{ segmentStart, ClosestPointOnBox(segmentStart, box) };
		float         nearestDistanceSquared = core::LengthSquared(nearest.pointA - nearest.pointB);

		const auto keepIfNearer = [&](const ClosestPoints& candidate) {
			const float distanceSquared = core::LengthSquared(candidate.pointA - candidate.pointB);
			if (distanceSquared < nearestDistanceSquared) {
				nearestDistanceSquared = distanceSquared;
				nearest                = candidate;
			}
		};

		keepIfNearer(ClosestPoints{ segmentEnd, ClosestPointOnBox(segmentEnd, box) });

		// 辺は、軸ごとにその軸と平行な4本
		for (int axis = 0; axis < 3; ++axis) {
			const int           sideAxisA  = (axis + 1) % 3;
			const int           sideAxisB  = (axis + 2) % 3;
			const core::Vector3 halfLength = axes[axis] * halfSize[axis];
			for (const float signA : { -1.0f, 1.0f }) {
				for (const float signB : { -1.0f, 1.0f }) {
					const core::Vector3 edgeCenter = box.center + axes[sideAxisA] * (halfSize[sideAxisA] * signA) + axes[sideAxisB] * (halfSize[sideAxisB] * signB);
					keepIfNearer(ClosestPointsSegmentSegment(segmentStart, segmentEnd, edgeCenter - halfLength, edgeCenter + halfLength));
				}
			}
		}

		return nearest;
	}
} // namespace fangEngine::physics
