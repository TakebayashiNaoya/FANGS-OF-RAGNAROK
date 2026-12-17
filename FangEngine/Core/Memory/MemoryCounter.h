/**
 * @file MemoryCounter.h
 * @brief 種類ごとのメモリの量を数えるクラス
 */
#pragma once
#include <cstddef>


namespace fangEngine::core
{
	/**
	 * @brief メモリの種類。CPUとGPUで同じ種類を使う
	 */
	enum EnMemoryCategory
	{
		enMemoryCategory_Asset,     // 起動のときに読むモデルやテクスチャ
		enMemoryCategory_Physics,   // Joltの世界や形
		enMemoryCategory_Animation, // ozzの骨格とクリップ、キャラクターごとの姿勢
		enMemoryCategory_Render,    // バックバッファや定数バッファなど、描画の仕組みが持つ物
		enMemoryCategory_Audio,     // miniaudioのエンジンと、デコードした音
		enMemoryCategory_Debug,     // ImGuiやデバッグの線など、製品では使わない物
		enMemoryCategory_Other,     // どれにも入らない物
		enMemoryCategory_Num
	};


	/**
	 * @brief 種類ごとのメモリの量を数えるクラス
	 */
	class MemoryCounter
	{
	public:
		void Add(EnMemoryCategory category, size_t size);

		/** 足した量より多く引くとassertで止まる */
		void Subtract(EnMemoryCategory category, size_t size);

		inline size_t GetSize(EnMemoryCategory category) const { return m_sizes[category]; }
		size_t GetTotalSize() const;


	private:
		size_t m_sizes[enMemoryCategory_Num] = {};
	};
} // namespace fangEngine::core
