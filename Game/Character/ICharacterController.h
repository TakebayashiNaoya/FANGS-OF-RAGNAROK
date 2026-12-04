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
	 * @details プレイヤーはパッドを読み、敵はAIで決める。どちらもCharacterCommandを書くだけにする。
	 */
	class ICharacterController
	{
	public:
		virtual ~ICharacterController() = default;

		/**
		 * @param character 操作するキャラクター。AIが自分の位置を読むために渡す
		 * @param command 書き込む先。前のフレームの値が入っている
		 */
		virtual void Update(const Character& character, CharacterCommand& command) = 0;
	};
} // namespace game
