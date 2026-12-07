/**
 * @file PhysicsWorld.cpp
 * @brief 当たりを作り、消し、動かす窓口の実装
 */
#include "PhysicsWorld.h"
#include <cfloat>
#include "Core/Log.h"
#include "Core/Math/Math.h"
#include "Physics/Shape/WorldShape.h"


namespace fangEngine::physics
{
	namespace
	{
		// α版の数(狼1、敵20、牙と攻撃の球、部屋の箱)に余裕を持たせた数
		constexpr size_t MAX_SPHERES  = 256;
		constexpr size_t MAX_CAPSULES = 64;
		constexpr size_t MAX_BOXES    = 256;
		constexpr size_t MAX_MESHES   = 16;

		/**
		 * @brief 入れ物から枠を1つ取り、形によらない部分を埋める
		 * @return 取れなければnullptr
		 */
		template <typename TCollider>
		TCollider* CreateCollider(ColliderPool<TCollider>& pool, const wchar_t* fullMessage, std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position, const core::Quaternion& rotation)
		{
			if (layer >= MAX_COLLISION_LAYERS) {
				core::LogError(L"当たりの層の番号が大きすぎます");
				return nullptr;
			}

			TCollider* collider = pool.Create();
			if (collider == nullptr) {
				core::LogError(fullMessage);
				return nullptr;
			}

			collider->layer = layer;
			collider->owner = owner;
			collider->position = position;
			collider->rotation = rotation;
			return collider;
		}

		Bounds ComputeColliderBounds(const ColliderBase& collider)
		{
			switch (collider.id.shapeType)
			{
			case enShapeType_Sphere:  return ComputeBounds(ToWorld(static_cast<const SphereCollider&>(collider)));
			case enShapeType_Capsule: return ComputeBounds(ToWorld(static_cast<const CapsuleCollider&>(collider)));
			case enShapeType_Box:     return ComputeBounds(ToWorld(static_cast<const BoxCollider&>(collider)));
			case enShapeType_Mesh:    return ComputeBounds(ToWorld(static_cast<const MeshCollider&>(collider)));
			default:
				// 絞らずに入口へ渡し、入口のLogErrorで知らせる
				return Bounds{ core::Vector3{ -FLT_MAX, -FLT_MAX, -FLT_MAX }, core::Vector3{ FLT_MAX, FLT_MAX, FLT_MAX } };
			}
		}

		// メッシュは三角形ごとに撃ち、いちばん近い当たりを取る
		bool RaycastMesh(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const Bounds& rayBounds, const WorldMesh& mesh, RaycastHit& hit)
		{
			bool isHit = false;
			for (const WorldTriangle& triangle : mesh.triangles) {
				if (Intersects(rayBounds, ComputeBounds(triangle)) == false) continue;

				RaycastHit candidate;
				if (RaycastTriangle(start, direction, maxDistance, triangle, candidate) == false) continue;
				if (isHit && hit.distance <= candidate.distance) continue;

				hit = candidate;
				isHit = true;
			}
			return isHit;
		}

		bool RaycastCollider(const core::Vector3& start, const core::Vector3& direction, float maxDistance, const Bounds& rayBounds, const ColliderBase& collider, RaycastHit& hit)
		{
			switch (collider.id.shapeType)
			{
			case enShapeType_Sphere:  return RaycastSphere(start, direction, maxDistance, ToWorld(static_cast<const SphereCollider&>(collider)), hit);
			case enShapeType_Capsule: return RaycastCapsule(start, direction, maxDistance, ToWorld(static_cast<const CapsuleCollider&>(collider)), hit);
			case enShapeType_Box:     return RaycastBox(start, direction, maxDistance, ToWorld(static_cast<const BoxCollider&>(collider)), hit);
			case enShapeType_Mesh:    return RaycastMesh(start, direction, maxDistance, rayBounds, ToWorld(static_cast<const MeshCollider&>(collider)), hit);
			default:
				core::LogError(L"形の種類が正しくありません");
				return false;
			}
		}
	}


	PhysicsWorld* PhysicsWorld::m_instance = nullptr;


	bool PhysicsWorld::Initialize()
	{
		m_spheres.Initialize(enShapeType_Sphere, MAX_SPHERES);
		m_capsules.Initialize(enShapeType_Capsule, MAX_CAPSULES);
		m_boxes.Initialize(enShapeType_Box, MAX_BOXES);
		m_meshes.Initialize(enShapeType_Mesh, MAX_MESHES);
		return true;
	}


	ColliderId PhysicsWorld::CreateSphere(std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position, float radius, float scale)
	{
		SphereCollider* sphere = CreateCollider(m_spheres, L"球の当たりの枠が足りません", layer, owner, position, core::Quaternion::IDENTITY);
		if (sphere == nullptr) return ColliderId{};

		sphere->radius = radius;
		sphere->scale = scale;
		return sphere->id;
	}


	ColliderId PhysicsWorld::CreateCapsule(std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position, const core::Quaternion& rotation, float radius, float height, float scale)
	{
		// heightは半球を含めた全高
		if (height < radius * 2.0f) {
			core::LogError(L"カプセルの高さが直径より小さいです");
			return ColliderId{};
		}

		CapsuleCollider* capsule = CreateCollider(m_capsules, L"カプセルの当たりの枠が足りません", layer, owner, position, rotation);
		if (capsule == nullptr) return ColliderId{};

		capsule->radius = radius;
		capsule->halfSegmentLength = height * 0.5f - radius;
		capsule->scale = scale;
		return capsule->id;
	}


	ColliderId PhysicsWorld::CreateBox(std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& size, const core::Vector3& scale)
	{
		BoxCollider* box = CreateCollider(m_boxes, L"箱の当たりの枠が足りません", layer, owner, position, rotation);
		if (box == nullptr) return ColliderId{};

		box->halfSize = size * 0.5f;
		box->scale = scale;
		return box->id;
	}


	ColliderId PhysicsWorld::CreateMesh(std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position, const core::Quaternion& rotation, std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices, const core::Vector3& scale)
	{
		if (indices.size() % 3 != 0) {
			core::LogError(L"メッシュの添字の数が3の倍数ではありません");
			return ColliderId{};
		}
		for (const std::uint32_t index : indices) {
			if (index >= vertices.size()) {
				core::LogError(L"メッシュの添字が頂点の数を超えています");
				return ColliderId{};
			}
		}

		MeshCollider* mesh = CreateCollider(m_meshes, L"メッシュの当たりの枠が足りません", layer, owner, position, rotation);
		if (mesh == nullptr) return ColliderId{};

		mesh->vertices.assign(vertices.begin(), vertices.end());
		mesh->indices.assign(indices.begin(), indices.end());
		mesh->scale = scale;
		BakeWorldTriangles(*mesh);
		MarkFlatEdges(*mesh);
		return mesh->id;
	}


	void PhysicsWorld::Destroy(ColliderId id)
	{
		switch (id.shapeType)
		{
		case enShapeType_Sphere:  m_spheres.Destroy(id); break;
		case enShapeType_Capsule: m_capsules.Destroy(id); break;
		case enShapeType_Box:     m_boxes.Destroy(id); break;
		case enShapeType_Mesh:    m_meshes.Destroy(id); break;
		default: break;
		}
	}


	void PhysicsWorld::SetTransform(ColliderId id, const core::Vector3& position, const core::Quaternion& rotation)
	{
		ColliderBase* collider = Find(id);
		if (collider == nullptr) return;

		collider->position = position;
		collider->rotation = rotation;
		if (id.shapeType == enShapeType_Mesh) BakeWorldTriangles(static_cast<MeshCollider&>(*collider));
	}


	void PhysicsWorld::SetEnabled(ColliderId id, bool isEnabled)
	{
		ColliderBase* collider = Find(id);
		if (collider == nullptr) return;

		collider->isEnabled = isEnabled;
	}


	bool PhysicsWorld::IsValid(ColliderId id) const
	{
		return Find(id) != nullptr;
	}


	void PhysicsWorld::SetLayersCollide(std::uint8_t layerA, std::uint8_t layerB, bool collide)
	{
		if (layerA >= MAX_COLLISION_LAYERS || layerB >= MAX_COLLISION_LAYERS) {
			core::LogError(L"当たりの層の番号が大きすぎます");
			return;
		}

		m_layersCollide[layerA][layerB] = collide;
		m_layersCollide[layerB][layerA] = collide;
	}


	bool PhysicsWorld::GetLayersCollide(std::uint8_t layerA, std::uint8_t layerB) const
	{
		if (layerA >= MAX_COLLISION_LAYERS || layerB >= MAX_COLLISION_LAYERS) return false;
		return m_layersCollide[layerA][layerB];
	}


	bool PhysicsWorld::Sweep(ColliderId moving, const core::Vector3& displacement, SweepResult& result) const
	{
		const ColliderBase* self = Find(moving);
		if (self == nullptr) return false;

		const Bounds searchBounds = ComputeSweepBounds(ComputeColliderBounds(*self), displacement);

		bool isHit = false;
		const auto visit = [&](const ColliderBase& other) {
			if (&other == self || other.isEnabled == false) return;
			if (GetLayersCollide(self->layer, other.layer) == false) return;
			if (Intersects(searchBounds, ComputeColliderBounds(other)) == false) return;

			SweepHit hit;
			if (SweepColliders(*self, displacement, other, hit) == false) return;
			if (isHit && result.hit.moveRatio <= hit.moveRatio) return;

			result = SweepResult{ other.id, hit };
			isHit = true;
		};
		m_spheres.ForEach(visit);
		m_capsules.ForEach(visit);
		m_boxes.ForEach(visit);
		m_meshes.ForEach(visit);
		return isHit;
	}


	bool PhysicsWorld::Raycast(const core::Vector3& start, const core::Vector3& direction, float maxDistance, std::uint8_t layer, RaycastResult& result) const
	{
		const Bounds rayBounds = ComputeSweepBounds(Bounds{ start, start }, direction * maxDistance);

		bool isHit = false;
		const auto visit = [&](const ColliderBase& other) {
			if (other.isEnabled == false) return;
			if (GetLayersCollide(layer, other.layer) == false) return;
			if (Intersects(rayBounds, ComputeColliderBounds(other)) == false) return;

			RaycastHit hit;
			if (RaycastCollider(start, direction, maxDistance, rayBounds, other, hit) == false) return;
			if (isHit && result.hit.distance <= hit.distance) return;

			result = RaycastResult{ other.id, hit };
			isHit = true;
		};
		m_spheres.ForEach(visit);
		m_capsules.ForEach(visit);
		m_boxes.ForEach(visit);
		m_meshes.ForEach(visit);
		return isHit;
	}


	bool PhysicsWorld::RaycastBetween(const core::Vector3& start, const core::Vector3& end, std::uint8_t layer, RaycastResult& result) const
	{
		const float distance = core::Distance(start, end);
		if (distance < core::NEARLY_EQUAL_TOLERANCE) return false;

		return Raycast(start, (end - start) / distance, distance, layer, result);
	}


	ColliderBase* PhysicsWorld::Find(ColliderId id)
	{
		return const_cast<ColliderBase*>(static_cast<const PhysicsWorld&>(*this).Find(id));
	}


	const ColliderBase* PhysicsWorld::Find(ColliderId id) const
	{
		switch (id.shapeType)
		{
		case enShapeType_Sphere:  return m_spheres.Find(id);
		case enShapeType_Capsule: return m_capsules.Find(id);
		case enShapeType_Box:     return m_boxes.Find(id);
		case enShapeType_Mesh:    return m_meshes.Find(id);
		default:                  return nullptr;
		}
	}
} // namespace fangEngine::physics
