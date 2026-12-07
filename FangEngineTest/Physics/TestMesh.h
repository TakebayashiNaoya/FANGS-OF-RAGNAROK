/**
 * @file TestMesh.h
 * @brief テストで使う、箱の形と床のメッシュ
 * @details 箱のコライダーと同じ配置のメッシュを作り、同じ答えになるかを比べる。
 */
#pragma once
#include <array>
#include <cstdint>
#include <span>
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "Physics/Shape/Collider.h"
#include "Physics/Shape/WorldShape.h"


namespace fangEngine::test
{
	// 1辺2mの箱。頂点の番号の1、2、4の位がx、y、zの+側
	constexpr std::array<core::Vector3, 8> BOX_MESH_VERTICES = {
		core::Vector3{ -1.0f, -1.0f, -1.0f },
		core::Vector3{ 1.0f, -1.0f, -1.0f },
		core::Vector3{ -1.0f, 1.0f, -1.0f },
		core::Vector3{ 1.0f, 1.0f, -1.0f },
		core::Vector3{ -1.0f, -1.0f, 1.0f },
		core::Vector3{ 1.0f, -1.0f, 1.0f },
		core::Vector3{ -1.0f, 1.0f, 1.0f },
		core::Vector3{ 1.0f, 1.0f, 1.0f },
	};

	constexpr std::array<std::uint32_t, 36> BOX_MESH_INDICES = {
		0, 4, 6, 0, 6, 2, // -X
		1, 3, 7, 1, 7, 5, // +X
		0, 1, 5, 0, 5, 4, // -Y
		2, 6, 7, 2, 7, 3, // +Y
		0, 2, 3, 0, 3, 1, // -Z
		4, 5, 7, 4, 7, 6, // +Z
	};

	// y = 0の、1辺2mの正方形の床。対角線で三角形2枚に分ける
	constexpr std::array<core::Vector3, 4> FLOOR_MESH_VERTICES = {
		core::Vector3{ -1.0f, 0.0f, -1.0f },
		core::Vector3{ 1.0f, 0.0f, -1.0f },
		core::Vector3{ 1.0f, 0.0f, 1.0f },
		core::Vector3{ -1.0f, 0.0f, 1.0f },
	};

	constexpr std::array<std::uint32_t, 6> FLOOR_MESH_INDICES = { 0, 1, 2, 0, 2, 3 };


	/**
	 * @brief PhysicsWorld::CreateMeshと同じ手順でメッシュを作る
	 * @details 世界の三角形は戻り値が持つので、ToWorldで使う間は戻り値を残しておく。
	 */
	inline physics::MeshCollider MakeMesh(std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale)
	{
		physics::MeshCollider mesh;
		mesh.position = position;
		mesh.rotation = rotation;
		mesh.scale = scale;
		mesh.vertices.assign(vertices.begin(), vertices.end());
		mesh.indices.assign(indices.begin(), indices.end());
		physics::BakeWorldTriangles(mesh);
		physics::MarkFlatEdges(mesh);
		return mesh;
	}


	inline physics::MeshCollider MakeBoxMesh(const core::Vector3& center, const core::Vector3& halfSize = core::Vector3::ONE, const core::Quaternion& rotation = core::Quaternion::IDENTITY)
	{
		return MakeMesh(BOX_MESH_VERTICES, BOX_MESH_INDICES, center, rotation, halfSize);
	}


	inline physics::MeshCollider MakeFloorMesh(const core::Vector3& center, float halfWidth)
	{
		return MakeMesh(FLOOR_MESH_VERTICES, FLOOR_MESH_INDICES, center, core::Quaternion::IDENTITY, core::Vector3{ halfWidth, 1.0f, halfWidth });
	}
} // namespace fangEngine::test
