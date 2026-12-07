/**
 * @file CollisionDispatch.h
 * @brief 2つの当たりの形の種類を見て、組に合う計算の関数を選ぶ入口
 */
#pragma once
#include "Core/Math/Vector.h"
#include "Physics/Shape/Collider.h"
#include "Physics/Collision/Sweep.h"


namespace fangEngine::physics
{
	/**
	 * @details 引数の順を入れ替えても同じ答えを返す。
	 */
	bool OverlapColliders(const ColliderBase& a, const ColliderBase& b);

	/**
	 * @details 番号の小さい形を動く側にして解き、入れ替えたときは答えを元の向きに戻す。
	 */
	bool SweepColliders(const ColliderBase& moving, const core::Vector3& displacement, const ColliderBase& target, SweepHit& hit);
} // namespace fangEngine::physics
