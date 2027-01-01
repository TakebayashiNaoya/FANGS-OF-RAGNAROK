/**
 * @file SlotPool.h
 * @brief 決まった数の枠に値を入れ、番号で引くクラス
 */
#pragma once
#include <cassert>
#include <cstddef>
#include <cstdint>

#include "Core/Memory/FixedArray.h"
#include "Core/Memory/IdAllocator.h"
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	/**
	 * @brief 決まった数の枠に値を入れ、番号で引くクラス
	 * @details 空いている番号はIdAllocatorが配り、枠の配列はMemoryから取る。
	 */
	template <typename T, size_t N>
	class SlotPool : private Noncopyable
	{
	public:
		static constexpr std::uint32_t INVALID_ID = IdAllocator<N>::INVALID_ID;

		SlotPool(EnMemoryCategory category, const char* tag)
			: m_slots(category, tag, N) {}

		// TODO：Memory&を渡す所がなくなったら消す
		SlotPool(Memory&, EnMemoryCategory category, const char* tag)
			: SlotPool(category, tag) {}

		/** @brief 空いている枠に値を入れ、その番号を返す。空きがなければINVALID_IDを返す */
		[[nodiscard]] std::uint32_t Add(const T& value)
		{
			const std::uint32_t id = m_ids.Allocate();
			if (id == INVALID_ID) return INVALID_ID;

			m_slots[id] = value;
			return id;
		}

		/** @brief 枠を空け、中身を最初の値に戻す */
		void Remove(std::uint32_t id)
		{
			m_ids.Free(id);
			m_slots[id] = T{};
		}

		bool IsAllocated(std::uint32_t id) const { return m_ids.IsAllocated(id); }

		const IdAllocator<N>& GetIds() const { return m_ids; }

		T& operator[](std::uint32_t id)
		{
			assert(IsAllocated(id));
			return m_slots[id];
		}

		const T& operator[](std::uint32_t id) const
		{
			assert(IsAllocated(id));
			return m_slots[id];
		}


	private:
		IdAllocator<N> m_ids;
		FixedArray<T>  m_slots;
	};
} // namespace fangEngine::core
