/**
 * @file ActionState.h
 * @brief 1つのアクションの状態
 */
#pragma once
#include "Core/Math/Vector.h"


namespace fangEngine::input
{
	/**
	 * @brief 1つのアクションの、今のフレームの状態
	 * @details 押した瞬間と離した瞬間は、前のフレームとの差で決める。
	 */
	class ActionState
	{
	public:
		bool IsDown() const { return m_isDown; }
		bool IsPressed() const { return m_isDown && m_wasDown == false; }
		bool IsReleased() const { return m_isDown == false && m_wasDown; }
		const core::Vector2& GetVector2() const { return m_vector2; }

		/**
		 * @brief 今のフレームの値に入れ替える
		 * @details 前のフレームとの差が壊れないよう、1フレームに1回だけ呼ぶ。
		 */
		void Update(bool isDown, const core::Vector2& vector2)
		{
			m_wasDown = m_isDown;
			m_isDown  = isDown;
			m_vector2 = vector2;
		}


	private:
		core::Vector2 m_vector2{};
		bool          m_isDown  = false;
		bool          m_wasDown = false;
	};
} // namespace fangEngine::input
