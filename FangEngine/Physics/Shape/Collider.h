/**
 * @file Collider.h
 * @brief 当たりの形のデータ
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "Physics/Shape/WorldShape.h"


namespace fangEngine::gameObject
{
	class IGameObject;
}


namespace fangEngine::physics
{
	// 当たりの形の形状
	enum EnShapeType
	{
		enShapeType_Sphere,
		enShapeType_Capsule,
		enShapeType_Box,
		enShapeType_Mesh,
		enShapeType_Num,
	};

	// エンジンが持つのは層の番号だけ。名前と当たる組はゲームが決める
	constexpr size_t MAX_COLLISION_LAYERS = 32;


	/**
	 * @brief 当たりを指すID
	 */
	struct ColliderId
	{
		EnShapeType   shapeType = enShapeType_Num;
		std::uint32_t index     = 0; // 形ごとの入れ物の中の番号
	};


	/**
	 * @brief 形によらない当たりの部分
	 * @details 形ごとに大きさが違い、親の型の配列には入らないため、仮想関数は持たず形ごとの入れ物に分けて置く。
	 */
	struct ColliderBase
	{
		ColliderId               id{};
		std::uint8_t             layer     = 0;
		bool                     isEnabled = true;    // 有効/無効
		gameObject::IGameObject* owner     = nullptr; // 当たり判定の持ち主
		core::Vector3            position{};          // 中心座標
		core::Quaternion         rotation{};
	};


	struct SphereCollider : ColliderBase
	{
		float radius = 0.0f;
		float scale  = 1.0f;
	};


	struct CapsuleCollider : ColliderBase
	{
		float radius            = 0.0f;
		float halfSegmentLength = 0.0f; // 中心から半球の中心まで
		float scale             = 1.0f;
	};


	struct BoxCollider : ColliderBase
	{
		core::Vector3 halfSize{};
		core::Vector3 scale = core::Vector3::ONE;
	};


	struct MeshCollider : ColliderBase
	{
		std::vector<core::Vector3> vertices;
		std::vector<std::uint32_t> indices; // 3つで三角形1つ
		core::Vector3              scale = core::Vector3::ONE;
		std::vector<WorldTriangle> worldTriangles; // BakeWorldTrianglesが作る
		std::vector<std::uint8_t>  flatEdgeMasks;  // MarkFlatEdgesが作る
	};
} // namespace fangEngine::physics
