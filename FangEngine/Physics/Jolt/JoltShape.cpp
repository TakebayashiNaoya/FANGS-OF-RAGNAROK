/**
 * @file JoltShape.cpp
 * @brief Joltの形を作る関数の実装。
 */
#include "JoltShape.h"

#include <utility>

#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>

#include "Physics/Jolt/PhysicsWorldImpl.h"


namespace fangEngine::physics
{
	namespace
	{
		// 失敗した結果から形を取り出すと、エラーの文字列を形として読んで落ちるため、先に確かめる。
		JPH::RefConst<JPH::Shape> GetShapeOrNull(const JPH::ShapeSettings::ShapeResult& result)
		{
			if (result.HasError()) return nullptr;
			return result.Get();
		}
	} // namespace


	JPH::RefConst<JPH::Shape> CreateBoxShape(const core::Vector3& size)
	{
		// Joltの箱は中心から面までの長さで作るため、全幅を半分にする。
		const JPH::BoxShapeSettings shape(ToJoltVector(size * 0.5f));
		// 参照の数が0になったときにdeleteされないよう、ローカル変数だと印を付ける。
		shape.SetEmbedded();
		return GetShapeOrNull(shape.Create());
	}


	JPH::RefConst<JPH::Shape> CreateSphereShape(float radius)
	{
		const JPH::SphereShapeSettings shape(radius);
		shape.SetEmbedded();
		return GetShapeOrNull(shape.Create());
	}


	JPH::RefConst<JPH::Shape> CreateCapsuleShapeAtFeet(float radius, float height)
	{
		// Joltのカプセルは中心が原点で、円柱の長さの半分と半径で作るため、全高の半分だけ上げ、全高の半分から半径を引いて渡す。
		const JPH::RotatedTranslatedShapeSettings shape(
			JPH::Vec3(0.0f, height * 0.5f, 0.0f),
			JPH::Quat::sIdentity(),
			new JPH::CapsuleShape(height * 0.5f - radius, radius)
		);
		shape.SetEmbedded();
		return GetShapeOrNull(shape.Create());
	}


	JPH::RefConst<JPH::Shape> CreateCapsuleShape(float radius, const core::Vector3& pointA, const core::Vector3& pointB)
	{
		// Joltのカプセルは、半球を除いた円柱の長さの半分で作る。
		const JPH::CapsuleShapeSettings shape(core::Distance(pointA, pointB) * 0.5f, radius);
		shape.SetEmbedded();
		return GetShapeOrNull(shape.Create());
	}


	JPH::RMat44 GetCapsuleTransform(const core::Vector3& pointA, const core::Vector3& pointB)
	{
		const JPH::Vec3 a = ToJoltVector(pointA);
		const JPH::Vec3 b = ToJoltVector(pointB);
		const JPH::Quat rotation = JPH::Quat::sFromTo(JPH::Vec3::sAxisY(), (b - a).Normalized());
		return JPH::RMat44::sRotationTranslation(rotation, (a + b) * 0.5f);
	}


	JPH::RefConst<JPH::Shape> CreateMeshShape(std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices)
	{
		JPH::VertexList joltVertices;
		joltVertices.reserve(vertices.size());
		for (const core::Vector3& vertex : vertices) {
			joltVertices.push_back(JPH::Float3(vertex.x, vertex.y, vertex.z));
		}

		// Joltは右手系の反時計回りを表にする。
		// 左手系の時計回りと同じ並びになるため、添字はそのまま渡す。
		JPH::IndexedTriangleList triangles;
		triangles.reserve(indices.size() / 3);
		for (size_t i = 0; i + 2 < indices.size(); i += 3) {
			triangles.push_back(JPH::IndexedTriangle(indices[i], indices[i + 1], indices[i + 2], 0));
		}

		const JPH::MeshShapeSettings shape(std::move(joltVertices), std::move(triangles));
		shape.SetEmbedded();
		return GetShapeOrNull(shape.Create());
	}
} // namespace fangEngine::physics
