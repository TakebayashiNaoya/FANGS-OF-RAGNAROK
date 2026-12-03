/**
 * @file GamepadState.h
 * @brief 1フレーム分のパッドの値をまとめたファイル
 */
#pragma once
#include <array>
#include "Core/Math/Vector.h"


namespace fangEngine::input
{
	/**
	 * @brief パッドのボタンの番号
	 * @details 機種で名前が変わるため、位置の名前で呼ぶ。
	 */
	enum EnGamepadButton
	{
		enGamepadButton_South,           // A、×
		enGamepadButton_East,            // B、○
		enGamepadButton_West,            // X、□
		enGamepadButton_North,           // Y、△
		enGamepadButton_LeftShoulder,    // LB、L1
		enGamepadButton_RightShoulder,   // RB、R1
		enGamepadButton_LeftStickPress,  // LS、L3
		enGamepadButton_RightStickPress, // RS、R3
		enGamepadButton_DPadUp,          // 上
		enGamepadButton_DPadDown,        // 下
		enGamepadButton_DPadLeft,        // 左
		enGamepadButton_DPadRight,       // 右
		enGamepadButton_Start,           // メニュー、OPTIONS
		enGamepadButton_Select,          // ビュー、CREATE
		enGamepadButton_Num
	};

	/**
	 * @brief パッドのスティックの番号
	 */
	enum EnGamepadStick
	{
		enGamepadStick_Left,
		enGamepadStick_Right,
		enGamepadStick_Num
	};

	/**
	 * @brief 1フレーム分のパッドの値。パッドがないときは全部が既定値
	 */
	struct GamepadState
	{
		std::array<bool, enGamepadButton_Num>         buttons{};
		std::array<core::Vector2, enGamepadStick_Num> sticks{}; // 右と上が+。遊びを除いてあり、長さは1以下
	};
} // namespace fangEngine::input
