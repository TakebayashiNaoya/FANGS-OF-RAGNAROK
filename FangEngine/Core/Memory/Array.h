/**
 * @file Array.h
 * @brief 作るときに1回だけ確保し、あとから大きさを変えない配列
 */
#pragma once
#include <cassert>
#include <cstddef>


namespace fangEngine::core
{
	/**
	 * @brief 作るときに1回だけ確保し、あとから大きさを変えない配列
	 * @details 毎フレーム通る道で確保しないために使う。std::arrayと違い、本体はヒープに置く。
	 * 範囲forで回せるよう、関数の名前は標準のコンテナに合わせる。
	 */
	template <typename T>
	class Array
	{
	public:
		Array() = default;
		~Array() { delete[] m_data; }

		Array(const Array&) = delete;
		Array& operator=(const Array&) = delete;

		/**
		 * @brief 要素をsize個確保する
		 * @details 前に確保していた要素は捨てる。
		 */
		void Create(size_t size)
		{
			assert(size > 0);
			delete[] m_data;
			m_data = new T[size]{};
			m_size = size;
		}

		// 範囲外はDebugだけassertで止める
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
		bool     empty() const noexcept { return m_size == 0; }

		T*       begin() noexcept { return m_data; }
		T*       end() noexcept { return m_data + m_size; }
		const T* begin() const noexcept { return m_data; }
		const T* end() const noexcept { return m_data + m_size; }


	private:
		T*     m_data = nullptr;
		size_t m_size = 0;
	};
} // namespace fangEngine::core
