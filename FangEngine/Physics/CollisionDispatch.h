/**
 * @file CollisionDispatch.h
 * @brief 2つの当たりの形の種類を見て、組に合う計算の関数を選ぶ入口
 */
#pragma once
#include "Physics/Collider.h"


namespace fangEngine::physics
{
	/**
	 * @details 引数の順を入れ替えても同じ答えを返す。
	 * まだ計算のない組は、LogErrorを出してfalseを返す。
	 */
	bool OverlapColliders(const ColliderBase& a, const ColliderBase& b);
} // namespace fangEngine::physics
