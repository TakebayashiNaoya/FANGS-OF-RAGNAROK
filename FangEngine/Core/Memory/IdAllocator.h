/**
 * @file IdAllocator.h
 * @brief 0からN-1の番号を配って返してもらうクラス
 */
#pragma once
#include <array>
#include <bitset>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	/**
	 * @brief 0からN-1の番号を配って返してもらうクラス
	 * @details 空いている番号を山に積んでおき、探さずに1回で取り出す。
	 * 中身の配列は持たない。番号で何を指すかは持ち主が決める。
	 */
	template <size_t N>
	class IdAllocator : private Noncopyable
	{
	public:
		static constexpr std::uint32_t INVALID_ID = static_cast<std::uint32_t>(N);

		IdAllocator()
		{
			// 0から順に配るため、大きい番号から積む
			for (size_t i = 0; i < N; ++i) {
				m_freeIds[i] = static_cast<std::uint32_t>(N - 1 - i);
			}
		}

		/** @brief 空いている番号を1つ配る。空きがなければINVALID_IDを返す */
		[[nodiscard]] std::uint32_t Allocate()
		{
			if (m_freeCount == 0) return INVALID_ID;

			--m_freeCount;
			const std::uint32_t id = m_freeIds[m_freeCount];
			m_isAllocated[id] = true;
			return id;
		}

		/** @brief 番号を返す */
		void Free(std::uint32_t id)
		{
			assert(IsAllocated(id));
			m_isAllocated[id] = false;
			m_freeIds[m_freeCount] = id;
			++m_freeCount;
		}

		bool IsAllocated(std::uint32_t id) const
		{
			assert(id < N);
			return m_isAllocated[id];
		}


	private:
		std::array<std::uint32_t, N> m_freeIds;       // 空いている番号の山。m_freeCountより前が空き
		size_t                       m_freeCount = N; // 空いている番号の数
		std::bitset<N>               m_isAllocated;   // 配った番号の印
	};
} // namespace fangEngine::core
