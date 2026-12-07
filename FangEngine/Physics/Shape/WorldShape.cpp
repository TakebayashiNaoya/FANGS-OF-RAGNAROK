/**
 * @file WorldShape.cpp
 * @brief 当たりの形をワールド座標の形に直す処理の実装
 */
#include "WorldShape.h"
#include <cmath>
#include "Core/Math/Quaternion.h"


namespace fangEngine::physics
{
	// 倍率はstd::absを通す。負の倍率(鏡に映した配置)でも大きさを正にするため
	WorldSphere ToWorld(const SphereCollider& collider)
	{
		return WorldSphere{ collider.position, collider.radius * std::abs(collider.scale) };
	}


	WorldCapsule ToWorld(const CapsuleCollider& collider)
	{
		// カプセルの軸はローカルの+Y
		const core::Vector3 halfSegment = core::Rotate(collider.rotation, core::Vector3::UP) * (collider.halfSegmentLength * std::abs(collider.scale));
		return WorldCapsule{
			collider.position - halfSegment,
			collider.position + halfSegment,
			collider.radius * std::abs(collider.scale),
		};
	}


	WorldBox ToWorld(const BoxCollider& collider)
	{
		return WorldBox{
			collider.position,
			core::Rotate(collider.rotation, core::Vector3::RIGHT),
			core::Rotate(collider.rotation, core::Vector3::UP),
			core::Rotate(collider.rotation, core::Vector3::FORWARD),
			core::Vector3{
				collider.halfSize.x * std::abs(collider.scale.x),
				collider.halfSize.y * std::abs(collider.scale.y),
				collider.halfSize.z * std::abs(collider.scale.z),
			},
		};
	}


	Bounds ComputeBounds(const WorldSphere& sphere)
	{
		const core::Vector3 extent{ sphere.radius, sphere.radius, sphere.radius };
		return Bounds{ sphere.center - extent, sphere.center + extent };
	}


	Bounds ComputeBounds(const WorldCapsule& capsule)
	{
		const core::Vector3 extent{ capsule.radius, capsule.radius, capsule.radius };
		const core::Vector3 minimum{
			std::fmin(capsule.pointA.x, capsule.pointB.x),
			std::fmin(capsule.pointA.y, capsule.pointB.y),
			std::fmin(capsule.pointA.z, capsule.pointB.z),
		};
		const core::Vector3 maximum{
			std::fmax(capsule.pointA.x, capsule.pointB.x),
			std::fmax(capsule.pointA.y, capsule.pointB.y),
			std::fmax(capsule.pointA.z, capsule.pointB.z),
		};
		return Bounds{ minimum - extent, maximum + extent };
	}


	Bounds ComputeBounds(const WorldBox& box)
	{
		// 世界の各軸への広がりは、箱の3軸を世界の軸へ射影した長さの和
		const core::Vector3 extent{
			std::abs(box.axisX.x) * box.halfSize.x + std::abs(box.axisY.x) * box.halfSize.y + std::abs(box.axisZ.x) * box.halfSize.z,
			std::abs(box.axisX.y) * box.halfSize.x + std::abs(box.axisY.y) * box.halfSize.y + std::abs(box.axisZ.y) * box.halfSize.z,
			std::abs(box.axisX.z) * box.halfSize.x + std::abs(box.axisY.z) * box.halfSize.y + std::abs(box.axisZ.z) * box.halfSize.z,
		};
		return Bounds{ box.center - extent, box.center + extent };
	}


	Bounds Merge(const Bounds& a, const Bounds& b)
	{
		return Bounds{
			core::Vector3{ std::fmin(a.minimum.x, b.minimum.x), std::fmin(a.minimum.y, b.minimum.y), std::fmin(a.minimum.z, b.minimum.z) },
			core::Vector3{ std::fmax(a.maximum.x, b.maximum.x), std::fmax(a.maximum.y, b.maximum.y), std::fmax(a.maximum.z, b.maximum.z) },
		};
	}


	bool Intersects(const Bounds& a, const Bounds& b)
	{
		return a.minimum.x <= b.maximum.x && b.minimum.x <= a.maximum.x
			&& a.minimum.y <= b.maximum.y && b.minimum.y <= a.maximum.y
			&& a.minimum.z <= b.maximum.z && b.minimum.z <= a.maximum.z;
	}
} // namespace fangEngine::physics
