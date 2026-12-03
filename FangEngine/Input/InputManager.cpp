/**
 * @file InputManager.cpp
 * @brief パッドを読み、アクションに直すクラスの実装
 */
#include "InputManager.h"
#include <array>
#include "Input/GamepadState.h"


namespace fangEngine::input
{
	namespace
	{
		struct ButtonBinding
		{
			Action          action;
			EnGamepadButton button;
		};

		struct StickBinding
		{
			Action         action;
			EnGamepadStick stick;
		};

		// 割り当ての表。
		// 1行をactions.jsonのbindingsの1要素と同じ形にしてあるため、JSONに替えるときはこの2つの表だけを置き換える。
		constexpr ButtonBinding BUTTON_BINDINGS[] = {
			{ Action::Attack, enGamepadButton_RightShoulder },
			{ Action::Roll,   enGamepadButton_East },
			{ Action::LockOn, enGamepadButton_RightStickPress },
		};

		constexpr StickBinding STICK_BINDINGS[] = {
			{ Action::Move, enGamepadStick_Left },
			{ Action::Look, enGamepadStick_Right },
		};
	}


	bool InputManager::Initialize()
	{
		return m_gamepadReader.Initialize();
	}


	void InputManager::Update()
	{
		const GamepadState gamepadState = m_gamepadReader.Read();

		// 1つのアクションに割り当てが2つ以上あっても、ActionStateの更新を1回にするため、先にまとめる
		std::array<bool, ACTION_NUM>          isDown{};
		std::array<core::Vector2, ACTION_NUM> vector2{};

		// ボタンは、どれか1つでも押されていれば押している
		for (const ButtonBinding& binding : BUTTON_BINDINGS) {
			const size_t actionIndex = static_cast<size_t>(binding.action);
			isDown[actionIndex] = isDown[actionIndex] || gamepadState.buttons[binding.button];
		}

		// 2軸は、長さが大きいほうを採る
		for (const StickBinding& binding : STICK_BINDINGS) {
			const size_t         actionIndex = static_cast<size_t>(binding.action);
			const core::Vector2& stick       = gamepadState.sticks[binding.stick];
			if (core::LengthSquared(stick) > core::LengthSquared(vector2[actionIndex])) {
				vector2[actionIndex] = stick;
			}
		}

		m_actions.Update(isDown, vector2);
	}
} // namespace fangEngine::input
