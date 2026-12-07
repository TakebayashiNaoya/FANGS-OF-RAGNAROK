/**
 * @file ICharacterController.h
 * @brief キャラクターを操作する役のインターフェース
 */
#pragma once
#include "CharacterCommand.h"


namespace game
{
	// 前方宣言
	class Character;


	/**
	 * @brief キャラクターを操作する役のインターフェース
	 */
	class ICharacterController
	{
	public:
		virtual ~ICharacterController() = default;
		virtual void Update(const Character& character, CharacterCommand& command) = 0;
	};
} // namespace game
