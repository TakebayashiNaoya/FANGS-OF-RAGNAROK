/**
 * @file WorldShape.h
 * @brief 位置・回転・倍率を掛け終えた、ワールド座標の形
 * @details 計算の関数は倍率も回転も知らずに済むよう、当たりの形を先にここへ直してから渡す。
 */
#pragma once
#include "Core/Math/Vector.h"
#include "Physics/Shape/Collider.h"


namespace fangEngine::physics
{
	struct WorldSphere
	{
		core::Vector3 center{};
		float         radius = 0.0f;
	};


	struct WorldCapsule
	{
		core::Vector3 pointA{}; // 芯の線分の両端(半球の中心)
		core::Vector3 pointB{};
		float         radius = 0.0f;
	};


	struct WorldBox
	{
		core::Vector3 center{};
		core::Vector3 axisX{}; // 箱のローカルの軸を世界へ回した向き。長さは1
		core::Vector3 axisY{};
		core::Vector3 axisZ{};
		core::Vector3 halfSize{}; // 3軸それぞれの、中心から面までの長さ
	};


	/**
	 * @brief 軸にそろった箱の範囲。ブロードフェーズで相手を絞るのに使う
	 */
	struct Bounds
	{
		core::Vector3 minimum{};
		core::Vector3 maximum{};
	};


	WorldSphere  ToWorld(const SphereCollider& collider);
	WorldCapsule ToWorld(const CapsuleCollider& collider);
	WorldBox     ToWorld(const BoxCollider& collider);

	Bounds ComputeBounds(const WorldSphere& sphere);
	Bounds ComputeBounds(const WorldCapsule& capsule);
	Bounds ComputeBounds(const WorldBox& box);

	Bounds Merge(const Bounds& a, const Bounds& b);
	bool   Intersects(const Bounds& a, const Bounds& b); // 面が触れているだけでも交わる扱い
} // namespace fangEngine::physics
