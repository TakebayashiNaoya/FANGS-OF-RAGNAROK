/**
 * @file SdlGamepadReader.h
 * @brief SDL3でパッドを読むクラス
 */
#pragma once
#include "Core/Noncopyable.h"


// 前方宣言
struct SDL_Gamepad;


namespace fangEngine::core
{
	// 前方宣言
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::input
{
	// 前方宣言
	struct GamepadState;


	/**
	 * @brief SDL3でPC版のパッドを読むクラス
	 * SDLの決まりで、Mainスレッドから呼ぶ
	 */
	class SdlGamepadReader : private core::Noncopyable
	{
	public:
		~SdlGamepadReader();
		bool Initialize(core::Memory& memory);

		/** @brief 抜き差しを反映し、今の値を読む */
		GamepadState Read();


	private:
		/** @brief 抜き差しを反映する */
		void UpdateConnection();

		/** @brief 最初に見つかったパッドを開く */
		void OpenFirstGamepad();


	private:
		SDL_Gamepad* m_gamepad     = nullptr;
		bool         m_initialized = false;
	};
} // namespace fangEngine::input
