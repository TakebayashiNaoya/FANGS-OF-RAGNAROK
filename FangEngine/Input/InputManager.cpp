/**
 * @file InputManager.cpp
 * @brief パッドとキーボードとマウスを読み、アクションに直すクラスの実装
 */
#include "InputManager.h"

#include <array>

#include "Core/GameTime.h"
#include "Core/Math/Math.h"

#include "Input/Gamepad/GamepadState.h"
#include "Input/KeyboardMouse/KeyboardMouseState.h"


namespace fangEngine::input
{
	namespace
	{
		/**
		 * @brief 2軸の値をどこから取るか
		 */
		enum EnVector2Source
		{
			enVector2Source_LeftStick,
			enVector2Source_RightStick,
			enVector2Source_WasdKeys,
			enVector2Source_ArrowKeys,
			enVector2Source_MouseDelta,
		};

		/**
		 * @brief 2軸の値をどう扱うか
		 */
		enum EnVector2Mode
		{
			enVector2Mode_Value, // 値×scale
			enVector2Mode_Rate,  // 値を速さとみなし、値×scale×deltaTimeでこのフレームの量にする
		};

		struct GamepadButtonBinding
		{
			Action          action;
			EnGamepadButton button;
		};

		struct KeyBinding
		{
			Action        action;
			EnKeyboardKey key;
		};

		struct MouseButtonBinding
		{
			Action        action;
			EnMouseButton button;
		};

		struct Vector2Binding
		{
			Action          action;
			EnVector2Source source;
			float           scale;
			EnVector2Mode   mode;
		};

		constexpr float LOOK_RATE         = core::DegreesToRadians(150.0f); // ラジアン毎秒
		constexpr float MOUSE_SENSITIVITY = 0.0025f;                        // マウスの1カウントで回すラジアン

		// 割り当ての表。
		// 1行をactions.jsonのbindingsの1要素と同じ形にしてあるため、JSONに替えるときはこの表だけを置き換える。
		constexpr GamepadButtonBinding GAMEPAD_BUTTON_BINDINGS[] = {
			{ Action::Attack, enGamepadButton_West },
			{ Action::Dodge,  enGamepadButton_East },
			{ Action::LockOn, enGamepadButton_RightStickPress },
			{ Action::Submit, enGamepadButton_South },
		};

		constexpr KeyBinding KEY_BINDINGS[] = {
			{ Action::Dodge,  enKeyboardKey_Space },
			{ Action::LockOn, enKeyboardKey_Q },
			{ Action::Submit, enKeyboardKey_Enter },
		};

		constexpr MouseButtonBinding MOUSE_BUTTON_BINDINGS[] = {
			{ Action::Attack, enMouseButton_Left },
		};

		constexpr Vector2Binding VECTOR2_BINDINGS[] = {
			{ Action::Move, enVector2Source_LeftStick,  1.0f,      enVector2Mode_Value },
			{ Action::Move, enVector2Source_WasdKeys,   1.0f,      enVector2Mode_Value },
			{ Action::Look, enVector2Source_RightStick, LOOK_RATE, enVector2Mode_Rate },
			{ Action::Look, enVector2Source_ArrowKeys,  LOOK_RATE, enVector2Mode_Rate },
			{ Action::Look, enVector2Source_MouseDelta, MOUSE_SENSITIVITY, enVector2Mode_Value },
		};

		/**
		 * @brief 上下左右の4つのキーを、右と上が+の2軸にする
		 * @details 逆向きを同時に押したら打ち消し、斜めは長さを1にする。
		 */
		core::Vector2 ReadKeyVector2(const KeyboardMouseState& state, EnKeyboardKey up, EnKeyboardKey down, EnKeyboardKey left, EnKeyboardKey right)
		{
			const core::Vector2 vector2{
				static_cast<float>(state.keys[right]) - static_cast<float>(state.keys[left]),
				static_cast<float>(state.keys[up]) - static_cast<float>(state.keys[down]),
			};
			return core::Normalize(vector2);
		}

		core::Vector2 ReadVector2Source(EnVector2Source source, const GamepadState& gamepadState, const KeyboardMouseState& keyboardMouseState)
		{
			switch (source)
			{
			case enVector2Source_LeftStick:
				return gamepadState.sticks[enGamepadStick_Left];
			case enVector2Source_RightStick:
				return gamepadState.sticks[enGamepadStick_Right];
			case enVector2Source_WasdKeys:
				return ReadKeyVector2(keyboardMouseState, enKeyboardKey_W, enKeyboardKey_S, enKeyboardKey_A, enKeyboardKey_D);
			case enVector2Source_ArrowKeys:
				return ReadKeyVector2(keyboardMouseState, enKeyboardKey_Up, enKeyboardKey_Down, enKeyboardKey_Left, enKeyboardKey_Right);
			case enVector2Source_MouseDelta:
				return keyboardMouseState.mouseDelta;
			}
			return core::Vector2::ZERO;
		}
	}


	void InputManager::Initialize(HWND window, core::Memory& memory)
	{
		m_keyboardMouseReader.Initialize(window);
		m_gamepadReader.Initialize(memory);
	}


	void InputManager::Update()
	{
		const GamepadState       gamepadState       = m_gamepadReader.Read();
		const KeyboardMouseState keyboardMouseState = m_keyboardMouseReader.Read();
		const float              deltaTime          = core::GameTime::GetInstance().GetDeltaTime();

		// 1つのアクションに割り当てが2つ以上あっても、ActionInputの更新を1回にするため、先にまとめる
		std::array<bool, ACTION_NUM>          isDown{};
		std::array<core::Vector2, ACTION_NUM> vector2{};

		// ボタンは、どれか1つでも押されていれば押している
		for (const GamepadButtonBinding& binding : GAMEPAD_BUTTON_BINDINGS) {
			const size_t actionIndex = static_cast<size_t>(binding.action);
			isDown[actionIndex] = isDown[actionIndex] || gamepadState.buttons[binding.button];
		}
		for (const KeyBinding& binding : KEY_BINDINGS) {
			const size_t actionIndex = static_cast<size_t>(binding.action);
			isDown[actionIndex] = isDown[actionIndex] || keyboardMouseState.keys[binding.key];
		}
		for (const MouseButtonBinding& binding : MOUSE_BUTTON_BINDINGS) {
			const size_t actionIndex = static_cast<size_t>(binding.action);
			isDown[actionIndex] = isDown[actionIndex] || keyboardMouseState.mouseButtons[binding.button];
		}

		// 2軸は、同じ単位にそろえてから、長さが大きいほうを採る
		for (const Vector2Binding& binding : VECTOR2_BINDINGS) {
			const size_t        actionIndex = static_cast<size_t>(binding.action);
			const float         scale       = binding.mode == enVector2Mode_Rate ? binding.scale * deltaTime : binding.scale;
			const core::Vector2 value       = ReadVector2Source(binding.source, gamepadState, keyboardMouseState) * scale;
			if (core::LengthSquared(value) > core::LengthSquared(vector2[actionIndex])) {
				vector2[actionIndex] = value;
			}
		}

		m_actions.Update(isDown, vector2);
	}
} // namespace fangEngine::input
