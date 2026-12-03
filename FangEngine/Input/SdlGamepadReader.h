/**
 * @file SdlGamepadReader.h
 * @brief SDL3でパッドを読むクラス
 */
#pragma once
#include "Core/Noncopyable.h"


// 前方宣言
struct SDL_Gamepad;


namespace fangEngine::input
{
	// 前方宣言
	struct GamepadState;


	/**
	 * @brief SDL3でPC版のパッドを読むクラス
	 * @details Xbox版ではSDL3が動かないため、SDLを呼ぶのはこのクラスの.cppだけにする。
	 * 読むのは1台だけで、最初に見つかった1台を抜かれるまで読む。
	 */
	class SdlGamepadReader : private core::Noncopyable
	{
	public:
		~SdlGamepadReader();

		/**
		 * @brief SDLのパッドの機能を初期化する
		 * @return 初期化できたらtrue、失敗したらfalse
		 */
		bool Initialize();

		/**
		 * @brief 抜き差しを反映し、今のパッドの値を読む
		 * @details SDLの決まりで、Mainスレッドから呼ぶ。
		 */
		GamepadState Read();


	private:
		/**
		 * @brief 抜き差しを反映する
		 * @details SDLの決まりで、Mainスレッドから呼ぶ。
		 */
		void UpdateConnection();
		/**
		 * @brief 最初に見つかったパッドを開く
		 * @details SDLの決まりで、Mainスレッドから呼ぶ。
		 */
		void OpenFirstGamepad();


	private:
		SDL_Gamepad* m_gamepad     = nullptr;
		bool         m_initialized = false;
	};
} // namespace fangEngine::input
