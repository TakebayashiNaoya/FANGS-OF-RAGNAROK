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
	 * @brief 番号の使い方を、Nを知らずに読むための口
	 * @details Nが違うIdAllocatorは別の型になるため、窓に並べるときはこの型で受ける。
	 */
	class IdUsage
	{
	public:
		virtual std::uint32_t GetCapacity() const = 0;
		virtual std::uint32_t GetUsedCount() const = 0;
		virtual std::uint32_t GetPeakCount() const = 0;
		virtual bool          IsAllocated(std::uint32_t id) const = 0;


	protected:
		~IdUsage() = default;
	};


	/**
	 * @brief 0からN-1の番号を配って返してもらうクラス
	 * @details 空いている番号を山に積んでおき、探さずに1回で取り出す。
	 * 中身の配列は持たない。番号で何を指すかは持ち主が決める。
	 */
	template <size_t N>
	class IdAllocator final : public IdUsage, private Noncopyable
	{
	public:
		// 番号なしを表す値。配るのは0〜N-1のため、Nはどの枠の番号とも重ならない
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
#ifdef FANG_DEBUG_OR_PROFILE
			if (GetUsedCount() > m_peakCount) {
				m_peakCount = GetUsedCount();
			}
#endif // FANG_DEBUG_OR_PROFILE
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

		bool IsAllocated(std::uint32_t id) const override
		{
			assert(id < N);
			return m_isAllocated[id];
		}

		std::uint32_t GetCapacity() const override { return static_cast<std::uint32_t>(N); }
		std::uint32_t GetUsedCount() const override { return static_cast<std::uint32_t>(N - m_freeCount); }

		/** @brief これまでに同時に使った数の最大。DebugとProfileだけで数える */
		std::uint32_t GetPeakCount() const override { return m_peakCount; }


	private:
		std::array<std::uint32_t, N> m_freeIds;       // 空いている番号の山。m_freeCountより前が空き
		size_t                       m_freeCount = N; // 空いている番号の数
		std::bitset<N>               m_isAllocated;   // 配った番号の印
		std::uint32_t                m_peakCount = 0;
	};
} // namespace fangEngine::core
