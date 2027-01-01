/**
 * @file FixedArray.h
 * @brief 作るときに1回だけ取り、あとから大きさを変えない配列
 */
#pragma once
#include <cassert>
#include <cstddef>
#include <memory>

#include "Core/Log.h"
#include "Core/Memory/Memory.h"
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	/**
	 * @brief 作るときに1回だけ取り、あとから大きさを変えない配列
	 * @details 本体はMemoryから種類とタグを付けて取る。std::arrayと違い、持ち主の中に埋まらない。
	 */
	template <typename T>
	class FixedArray : private Noncopyable
	{
		static_assert(alignof(T) <= 16, "16バイトを超える境界の型は入れられません");


	public:
		FixedArray(EnMemoryCategory category, const char* tag, size_t size)
			: m_size(size)
		{
			m_data = static_cast<T*>(Memory::GetInstance().MallocMemory(sizeof(T) * size, category, tag));
			if (m_data == nullptr) {
				Fatal(L"FixedArrayの確保に失敗しました。");
			}
			std::uninitialized_value_construct_n(m_data, size);
		}

		// TODO：Memory&を渡す所がなくなったら消す
		FixedArray(Memory&, EnMemoryCategory category, const char* tag, size_t size)
			: FixedArray(category, tag, size) {}

		~FixedArray()
		{
			std::destroy_n(m_data, m_size);
			Memory::GetInstance().FreeMemory(m_data);
		}

		T& operator[](size_t index)
		{
			assert(index < m_size);
			return m_data[index];
		}

		const T& operator[](size_t index) const
		{
			assert(index < m_size);
			return m_data[index];
		}

		T*       data() noexcept { return m_data; }
		const T* data() const noexcept { return m_data; }
		size_t   size() const noexcept { return m_size; }

		T*       begin() noexcept { return m_data; }
		T*       end() noexcept { return m_data + m_size; }
		const T* begin() const noexcept { return m_data; }
		const T* end() const noexcept { return m_data + m_size; }


	private:
		T*     m_data = nullptr;
		size_t m_size = 0;
	};
} // namespace fangEngine::core
