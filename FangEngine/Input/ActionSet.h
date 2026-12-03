/**
 * @file ActionSet.h
 * @brief 全部のアクションの状態をまとめたクラス
 */
#pragma once
#include <array>
#include "Core/Noncopyable.h"
#include "Core/Math/Vector.h"
#include "Input/Action.h"
#include "Input/ActionState.h"


namespace fangEngine::input
{
	/**
	 * @brief 全部のアクションの状態をまとめたクラス
	 * @details ゲームのコードが入力を読む口はこれだけにする。
	 * 写しを持つと更新されない値を読むため、コピーを禁止して参照で渡す。
	 */
	class ActionSet : private core::Noncopyable
	{
	public:
		const ActionState& Get(Action action) const { return m_states[static_cast<size_t>(action)]; }

		/**
		 * @brief 全部のアクションを今のフレームの値に入れ替える
		 * @param isDown アクションごとの、押しているか
		 * @param vector2 アクションごとの2軸の値
		 */
		void Update(const std::array<bool, ACTION_NUM>& isDown, const std::array<core::Vector2, ACTION_NUM>& vector2)
		{
			for (size_t actionIndex = 0; actionIndex < ACTION_NUM; actionIndex++) {
				m_states[actionIndex].Update(isDown[actionIndex], vector2[actionIndex]);
			}
		}


	private:
		std::array<ActionState, ACTION_NUM> m_states{};
	};
} // namespace fangEngine::input
