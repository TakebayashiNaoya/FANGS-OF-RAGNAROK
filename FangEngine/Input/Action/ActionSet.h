/**
 * @file ActionSet.h
 * @brief 全部のアクションの状態をまとめたクラス
 */
#pragma once
#include <array>

#include "Core/Noncopyable.h"
#include "Core/Math/Vector.h"

#include "Input/Action/Action.h"
#include "Input/Action/ActionInput.h"


namespace fangEngine::input
{
	/**
	 * @brief 全部のアクションの状態をまとめたクラス
	 */
	class ActionSet : private core::Noncopyable
	{
	public:
		const ActionInput& Get(Action action) const { return m_inputs[static_cast<size_t>(action)]; }

		void Update(const std::array<bool, ACTION_NUM>& isDown, const std::array<core::Vector2, ACTION_NUM>& vector2)
		{
			for (size_t actionIndex = 0; actionIndex < ACTION_NUM; actionIndex++) {
				m_inputs[actionIndex].Update(isDown[actionIndex], vector2[actionIndex]);
			}
		}


	private:
		std::array<ActionInput, ACTION_NUM> m_inputs{};
	};
} // namespace fangEngine::input
