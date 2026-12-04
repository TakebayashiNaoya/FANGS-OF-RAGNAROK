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
	 * @details Controllerが書き、Characterが読む。
	 *          プレイヤーと敵で同じ形にするため、向きはスティックの値ではなくワールドの向きで持つ。
	 */
	struct CharacterCommand
	{
		fangEngine::core::Vector3 moveDirection{};   // ワールドの水平な向きで長さ1。動かないときはZERO
		float                     moveAmount = 0.0f; // 0〜1
	};
} // namespace game
