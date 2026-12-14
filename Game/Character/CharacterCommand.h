/**
 * @file CharacterCommand.h
 * @brief キャラクターがこのフレームにしたいこと
 */
#pragma once
#include "Core/Math/Vector.h"


namespace game
{
	/**
	 * @brief キャラクターがこのフレームにしたいこと
	 */
	struct CharacterCommand
	{
		fangEngine::core::Vector3 moveDirection{};				// ワールドの水平な向きで長さ1。動かないときはZERO
		float                     moveAmount        = 0.0f;		// 0〜1
		bool                      isAttackRequested = false;	// このフレームに攻撃ボタンを押した
		fangEngine::core::Vector3 dodgeDirection{};				// 回避ボタンを押したフレームだけ、跳ぶワールドの水平な向きで長さ1。ほかはZERO


		/** @brief スティックが倒されているか */
		bool IsMoving() const { return fangEngine::core::LengthSquared(moveDirection) > 0.0f; }
		/** @brief このフレームに回避ボタンを押したか */
		bool IsDodgeRequested() const { return fangEngine::core::LengthSquared(dodgeDirection) > 0.0f; }
	};
} // namespace game
