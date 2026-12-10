/**
 * @file SdlMemory.h
 * @brief SDLの確保をcore::Memoryに通す関数
 */
#pragma once


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::input
{
	/**
	 * @brief SDLの確保と解放をmemoryに通す。SDL_Initより前に呼ぶ
	 * @details SDLは確保の関数をプロセスに1組しか持てないため、届け先のmemoryも1つだけ覚える。
	 * 別のmemoryを渡すとassertで止まる。
	 */
	void RegisterSdlAllocator(core::Memory& memory);

	/**
	 * @brief 覚えたmemoryを忘れる。SDL_Quitのあとに呼ぶ
	 * @details 関数は元に戻さない。
	 * SDLがまだ持っているブロックを元のfreeに渡すと壊れるため。
	 */
	void UnregisterSdlAllocator();
} // namespace fangEngine::input
