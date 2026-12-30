/**
 * @file RootMotion.h
 * @brief クリップのRootが動いたぶんを、キャラクターを動かす量に直す関数
 */
#pragma once
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"

#include "Resource/Animation/AnimationResource.h"


namespace fangEngine::animation
{
	/**
	 * @brief 1回のAdvanceでRootが動いたぶん。左手系
	 */
	struct RootMotion
	{
		core::Vector3 deltaPosition;   // 進める前のRootの向きから見た移動。+Zが前、+Xが右。メートル
		float         deltaYaw = 0.0f; // 向きの変化。+で右へ回る。ラジアン
	};


	/**
	 * @brief 前と今のRootの位置と向きから、動いたぶんを出す
	 * @details 移動は前のRootの向きから見た量にする。キャラクターは自分の回転で回すだけで使える。
	 */
	inline RootMotion CalculateRootMotion(const resource::RootTransform& previous, const resource::RootTransform& current)
	{
		// 前のRootの向きから見た移動に直す
		// Y軸まわりの回転の式は、右手系のozzとDirectXMathで同じ形のため、右手系の値のまま回せる
		const core::Quaternion toPreviousLocal = core::Quaternion::AngleAxis(core::Vector3::UP, -previous.yaw);
		const core::Vector3 deltaPosition = core::Rotate(toPreviousLocal, current.position - previous.position);
		const float deltaYaw = core::WrapAngle(current.yaw - previous.yaw);

		// ozzは右手系のため、xを裏返して左手系に直す。xを裏返すと、Y軸まわりの角度も逆になる
		return RootMotion{ core::Vector3{ -deltaPosition.x, deltaPosition.y, deltaPosition.z }, -deltaYaw };
	}


	/**
	 * @brief 動いたぶんを、キャラクターの回転で回したワールドの速度に直す
	 */
	inline core::Vector3 CalculateRootMotionVelocity(const RootMotion& rootMotion, const core::Quaternion& rotation, float deltaTime)
	{
		if (deltaTime <= 0.0f) return core::Vector3::ZERO;
		return core::Rotate(rotation, rootMotion.deltaPosition) / deltaTime;
	}
} // namespace fangEngine::animation
