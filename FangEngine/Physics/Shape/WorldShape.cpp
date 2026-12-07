/**
 * @file WorldShape.cpp
 * @brief 当たりの形をワールド座標の形に直す処理の実装
 */
#include "WorldShape.h"
#include <cfloat>
#include <cmath>
#include <unordered_map>
#include <algorithm>
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/Shape/Collider.h"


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


	WorldMesh ToWorld(const MeshCollider& collider)
	{
		return WorldMesh{ collider.worldTriangles, collider.flatEdgeMasks };
	}


	void BakeWorldTriangles(MeshCollider& collider)
	{
		// 三角形は両面で当てるので、負の倍率で裏返っても困らない。箱と違ってstd::absは通さない
		const auto toWorld = [&](std::uint32_t index) {
			const core::Vector3& vertex = collider.vertices[index];
			const core::Vector3 scaled{ vertex.x * collider.scale.x, vertex.y * collider.scale.y, vertex.z * collider.scale.z };
			return collider.position + core::Rotate(collider.rotation, scaled);
		};

		collider.worldTriangles.resize(collider.indices.size() / 3);
		for (size_t i = 0; i < collider.worldTriangles.size(); ++i) {
			collider.worldTriangles[i] = WorldTriangle{
				toWorld(collider.indices[i * 3]),
				toWorld(collider.indices[i * 3 + 1]),
				toWorld(collider.indices[i * 3 + 2]),
			};
		}
	}


	void MarkFlatEdges(MeshCollider& collider)
	{
		// 法線のなす角が5度以内なら平らとみなす。三角形は両面で当てるので、裏返しのつながりも平らに入れる
		const float FLAT_ANGLE_COSINE = std::cos(core::DegreesToRadians(5.0f));
		const std::uint8_t edgeBits[3] = { FLAT_EDGE_AB, FLAT_EDGE_BC, FLAT_EDGE_CA };

		const size_t triangleCount = collider.indices.size() / 3;
		std::vector<core::Vector3> normals(triangleCount);
		for (size_t triangle = 0; triangle < triangleCount; ++triangle) {
			const core::Vector3& a = collider.vertices[collider.indices[triangle * 3]];
			const core::Vector3& b = collider.vertices[collider.indices[triangle * 3 + 1]];
			const core::Vector3& c = collider.vertices[collider.indices[triangle * 3 + 2]];
			normals[triangle] = core::Normalize(core::Cross(b - a, c - a));
		}

		// 辺を両端の添字の組で突き合わせる。共有する三角形がちょうど2枚の辺だけを調べる
		struct EdgeOwners
		{
			size_t triangles[2] = {};
			int    edges[2]     = {};
			int    count        = 0;
		};
		std::unordered_map<std::uint64_t, EdgeOwners> edgeOwners;
		for (size_t triangle = 0; triangle < triangleCount; ++triangle) {
			for (int edge = 0; edge < 3; ++edge) {
				const std::uint32_t start = collider.indices[triangle * 3 + edge];
				const std::uint32_t end = collider.indices[triangle * 3 + (edge + 1) % 3];
				const std::uint64_t key = (static_cast<std::uint64_t>(std::min(start, end)) << 32) | std::max(start, end);
				EdgeOwners& owners = edgeOwners[key];
				if (owners.count < 2) {
					owners.triangles[owners.count] = triangle;
					owners.edges[owners.count] = edge;
				}
				++owners.count;
			}
		}

		collider.flatEdgeMasks.assign(triangleCount, 0);
		for (const auto& [key, owners] : edgeOwners) {
			if (owners.count != 2) continue;
			if (std::abs(core::Dot(normals[owners.triangles[0]], normals[owners.triangles[1]])) < FLAT_ANGLE_COSINE) continue;

			collider.flatEdgeMasks[owners.triangles[0]] |= edgeBits[owners.edges[0]];
			collider.flatEdgeMasks[owners.triangles[1]] |= edgeBits[owners.edges[1]];
		}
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


	Bounds ComputeBounds(const WorldTriangle& triangle)
	{
		return Bounds{
			core::Vector3{
				std::fmin(triangle.pointA.x, std::fmin(triangle.pointB.x, triangle.pointC.x)),
				std::fmin(triangle.pointA.y, std::fmin(triangle.pointB.y, triangle.pointC.y)),
				std::fmin(triangle.pointA.z, std::fmin(triangle.pointB.z, triangle.pointC.z)),
			},
			core::Vector3{
				std::fmax(triangle.pointA.x, std::fmax(triangle.pointB.x, triangle.pointC.x)),
				std::fmax(triangle.pointA.y, std::fmax(triangle.pointB.y, triangle.pointC.y)),
				std::fmax(triangle.pointA.z, std::fmax(triangle.pointB.z, triangle.pointC.z)),
			},
		};
	}


	Bounds ComputeBounds(const WorldMesh& mesh)
	{
		// 最小と最大を逆にしておくと、三角形がなければどの範囲とも交わらない
		Bounds bounds{ core::Vector3{ FLT_MAX, FLT_MAX, FLT_MAX }, core::Vector3{ -FLT_MAX, -FLT_MAX, -FLT_MAX } };
		for (const WorldTriangle& triangle : mesh.triangles) {
			bounds = Merge(bounds, ComputeBounds(triangle));
		}
		return bounds;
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
