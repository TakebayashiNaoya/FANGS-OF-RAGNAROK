/**
 * @file SdlMemory.h
 * @brief SDLの確保をcore::Memoryに通す関数
 */
#pragma once


namespace fangEngine::input
{
	/** @brief SDLの確保と解放をcore::Memoryに通す。SDL_Initより前に呼ぶ */
	void RegisterSdlAllocator();

	/**
	 * @brief SDLの確保と解放をcore::Memoryに通すのをやめる。SDL_Quitのあとに呼ぶ
	 * @details 関数は元に戻さない。
	 * SDLがまだ持っているブロックを元のfreeに渡すと壊れるため。
	 */
	void UnregisterSdlAllocator();
} // namespace fangEngine::input
