/**
 * @file PhysicsWorld.h
 * @brief 当たりを作り、消し、動かす窓口
 */
#pragma once
#include <array>
#include <cassert>
#include <cstdint>
#include <span>
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "Core/Noncopyable.h"
#include "Physics/Shape/Collider.h"
#include "Physics/Shape/ColliderPool.h"
#include "Physics/Collision/CollisionDispatch.h"
#include "Physics/Collision/Raycast.h"


namespace fangEngine::render
{
	class DebugLineRenderer;
}


namespace fangEngine::physics
{
	struct SweepResult
	{
		ColliderId collider{}; // 当たった相手
		SweepHit   hit{};
	};


	struct RaycastResult
	{
		ColliderId collider{}; // 当たった相手
		RaycastHit hit{};
	};


	/**
	 * @brief 当たりを作り、消し、動かす窓口
	 * @details ゲームは中の入れ物に触らず、この関数だけを呼ぶ。
	 * 当たらない層の組と、isEnabledがfalseの当たりは、調べる関数が飛ばす。
	 */
	class PhysicsWorld : private core::Noncopyable
	{
	public:
		/**
		 * @brief 形ごとの入れ物を確保する
		 * @details 確保はここだけで、あとから増やさない。
		 */
		bool Initialize();

		// 作れなかったら無効なIDを返す
		ColliderId CreateSphere(std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position, float radius, float scale);
		ColliderId CreateCapsule(std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position, const core::Quaternion& rotation, float radius, float height, float scale);
		ColliderId CreateBox(std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& size, const core::Vector3& scale);
		ColliderId CreateMesh(std::uint8_t layer, gameObject::IGameObject* owner, const core::Vector3& position, const core::Quaternion& rotation, std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices, const core::Vector3& scale);
		void Destroy(ColliderId id);

		void SetTransform(ColliderId id, const core::Vector3& position, const core::Quaternion& rotation);
		void SetEnabled(ColliderId id, bool isEnabled);
		bool IsValid(ColliderId id) const;

		/**
		 * @brief 2つの層が当たるかを決める
		 * @details [a][b]と[b][a]を同時に書く。書かなかった組は当たらない。
		 */
		void SetLayersCollide(std::uint8_t layerA, std::uint8_t layerB, bool collide);
		bool GetLayersCollide(std::uint8_t layerA, std::uint8_t layerB) const;

		/**
		 * @brief movingをdisplacementだけ動かして、最初に当たる相手を返す
		 * @details 自分、無効な相手、層の表で当たらない相手は飛ばす。
		 */
		bool Sweep(ColliderId moving, const core::Vector3& displacement, SweepResult& result) const;

		/**
		 * @brief startからdirectionへmaxDistanceまで撃って、いちばん近い相手を返す
		 * @details directionは長さ1。layerと当たる層の相手だけを調べ、無効な相手は飛ばす。
		 * 始点が形の中なら、その形には当たらない。
		 */
		bool Raycast(const core::Vector3& start, const core::Vector3& direction, float maxDistance, std::uint8_t layer, RaycastResult& result) const;

		// startとendが同じなら当たらない
		bool RaycastBetween(const core::Vector3& start, const core::Vector3& end, std::uint8_t layer, RaycastResult& result) const;

		/**
		 * @brief colliderと重なる当たりごとに、function(const ColliderBase&)を呼ぶ
		 * @details 自分と、無効な相手と、層の表で当たらない相手は飛ばす。持ち主は相手のownerで引く。
		 */
		template <typename TFunction>
		void ForEachOverlap(ColliderId collider, TFunction&& function) const
		{
			const ColliderBase* self = Find(collider);
			if (self == nullptr) return;

			const auto visit = [&](const ColliderBase& other) {
				if (&other == self || other.isEnabled == false) return;
				if (GetLayersCollide(self->layer, other.layer) == false) return;
				if (OverlapColliders(*self, other)) function(other);
			};
			m_spheres.ForEach(visit);
			m_capsules.ForEach(visit);
			m_boxes.ForEach(visit);
			m_meshes.ForEach(visit);
		}

		/**
		 * @brief 球・カプセル・箱を線で積む
		 * @details Debug/Profileだけ。無効な当たりは灰色で積む。
		 */
		void DrawDebug(render::DebugLineRenderer& lines) const;


	private:
		ColliderBase*       Find(ColliderId id);
		const ColliderBase* Find(ColliderId id) const;


	private:
		ColliderPool<SphereCollider>  m_spheres;
		ColliderPool<CapsuleCollider> m_capsules;
		ColliderPool<BoxCollider>     m_boxes;
		ColliderPool<MeshCollider>    m_meshes;

		std::array<std::array<bool, MAX_COLLISION_LAYERS>, MAX_COLLISION_LAYERS> m_layersCollide{};


		/**
		 * @brief シングルトン
		 */
	private:
		PhysicsWorld()  = default;
		~PhysicsWorld() = default;


	public:
		static void CreateInstance()
		{
			assert(m_instance == nullptr);
			m_instance = new PhysicsWorld();
		}

		static PhysicsWorld& GetInstance()
		{
			assert(m_instance != nullptr);
			return *m_instance;
		}

		static void DestroyInstance()
		{
			delete m_instance;
			m_instance = nullptr;
		}


	private:
		static PhysicsWorld* m_instance;
	};
} // namespace fangEngine::physics
