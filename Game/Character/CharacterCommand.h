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


		/** @brief スティックが倒されているか */
		bool IsMoving() const { return fangEngine::core::LengthSquared(moveDirection) > 0.0f; }
	};
} // namespace game
