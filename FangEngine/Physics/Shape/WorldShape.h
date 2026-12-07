/**
 * @file WorldShape.h
 * @brief 位置・回転・倍率を掛け終えた、ワールド座標の形
 * @details 計算の関数は倍率も回転も知らずに済むよう、当たりの形を先にここへ直してから渡す。
 */
#pragma once
#include <cstdint>
#include <span>
#include "Core/Math/Vector.h"


namespace fangEngine::physics
{
	// Collider.hがこのファイルを読むため、ここでは名前だけ
	struct SphereCollider;
	struct CapsuleCollider;
	struct BoxCollider;
	struct MeshCollider;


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


	struct WorldTriangle
	{
		core::Vector3 pointA{};
		core::Vector3 pointB{};
		core::Vector3 pointC{};
	};


	// 三角形の辺AB、BC、CAが、隣の三角形と平らにつながっているかの印
	constexpr std::uint8_t FLAT_EDGE_AB = 1 << 0;
	constexpr std::uint8_t FLAT_EDGE_BC = 1 << 1;
	constexpr std::uint8_t FLAT_EDGE_CA = 1 << 2;


	/**
	 * @details 三角形はMeshColliderが持ち続けるので、ここは参照だけ。
	 */
	struct WorldMesh
	{
		std::span<const WorldTriangle> triangles;
		std::span<const std::uint8_t>  flatEdgeMasks; // trianglesと同じ並び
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
	WorldMesh    ToWorld(const MeshCollider& collider);

	/**
	 * @brief 頂点に倍率・回転・位置を掛けて、世界の三角形を作り直す
	 * @details 作ったときと動かしたときに呼ぶ。聞かれるたびに全頂点を掛け直さないため。
	 */
	void BakeWorldTriangles(MeshCollider& collider);

	/**
	 * @brief 隣の三角形と平らにつながる辺に印を付ける
	 * @details スイープが、床の継ぎ目の辺に当たらないようにするため。
	 * 平らかどうかは回しても倍率を掛けても変わらないので、作ったときに1回だけ呼ぶ。
	 */
	void MarkFlatEdges(MeshCollider& collider);

	Bounds ComputeBounds(const WorldSphere& sphere);
	Bounds ComputeBounds(const WorldCapsule& capsule);
	Bounds ComputeBounds(const WorldBox& box);
	Bounds ComputeBounds(const WorldTriangle& triangle);
	Bounds ComputeBounds(const WorldMesh& mesh); // 三角形がなければ何とも交わらない範囲

	Bounds Merge(const Bounds& a, const Bounds& b);
	bool   Intersects(const Bounds& a, const Bounds& b); // 面が触れているだけでも交わる扱い
} // namespace fangEngine::physics
