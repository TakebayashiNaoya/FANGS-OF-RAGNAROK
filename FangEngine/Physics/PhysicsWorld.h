/**
 * @file PhysicsWorld.h
 * @brief 当たりを作り、消し、動かす窓口
 */
#pragma once
#include <array>
#include <cstdint>
#include <span>
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "Core/Noncopyable.h"
#include "Physics/Collider.h"
#include "Physics/ColliderPool.h"


namespace fangEngine::physics
{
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


	private:
		ColliderBase*       Find(ColliderId id);
		const ColliderBase* Find(ColliderId id) const;


	private:
		ColliderPool<SphereCollider>  m_spheres;
		ColliderPool<CapsuleCollider> m_capsules;
		ColliderPool<BoxCollider>     m_boxes;
		ColliderPool<MeshCollider>    m_meshes;

		std::array<std::array<bool, MAX_COLLISION_LAYERS>, MAX_COLLISION_LAYERS> m_layersCollide{};
	};
} // namespace fangEngine::physics
