/**
 * @file SdlGamepadReader.cpp
 * @brief SDL3でパッドを読むクラスの実装
 */
#include "SdlGamepadReader.h"
#include <iterator>
#include <SDL3/SDL.h>
#include "Input/Gamepad/GamepadState.h"
#include "Input/Gamepad/DeadZone.h"
#include "Input/Gamepad/SdlMemory.h"
#include "Core/Log.h"
#include "Core/Math/Math.h"


namespace fangEngine::input
{
	namespace
	{
		// EnGamepadButtonの順に並べた、SDLのボタン
		constexpr SDL_GamepadButton BUTTON_TABLE[] = {
			SDL_GAMEPAD_BUTTON_SOUTH,
			SDL_GAMEPAD_BUTTON_EAST,
			SDL_GAMEPAD_BUTTON_WEST,
			SDL_GAMEPAD_BUTTON_NORTH,
			SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
			SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
			SDL_GAMEPAD_BUTTON_LEFT_STICK,
			SDL_GAMEPAD_BUTTON_RIGHT_STICK,
			SDL_GAMEPAD_BUTTON_DPAD_UP,
			SDL_GAMEPAD_BUTTON_DPAD_DOWN,
			SDL_GAMEPAD_BUTTON_DPAD_LEFT,
			SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
			SDL_GAMEPAD_BUTTON_START,
			SDL_GAMEPAD_BUTTON_BACK,
		};
		static_assert(std::size(BUTTON_TABLE) == enGamepadButton_Num, "BUTTON_TABLEの数をEnGamepadButtonに合わせる");

		struct StickAxes
		{
			SDL_GamepadAxis horizontal;
			SDL_GamepadAxis vertical;
		};

		// EnGamepadStickの順に並べた、SDLの軸
		constexpr StickAxes STICK_TABLE[] = {
			{ SDL_GAMEPAD_AXIS_LEFTX,  SDL_GAMEPAD_AXIS_LEFTY },
			{ SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY },
		};
		static_assert(std::size(STICK_TABLE) == enGamepadStick_Num, "STICK_TABLEの数をEnGamepadStickに合わせる");

		/**
		 * @brief 軸の値を-1から1に直して読む
		 * @details SDLは-32768から32767で返すため、32767で割ってはみ出す分を収める。
		 */
		float ReadAxis(SDL_Gamepad* gamepad, SDL_GamepadAxis axis)
		{
			const float value = static_cast<float>(SDL_GetGamepadAxis(gamepad, axis)) / SDL_JOYSTICK_AXIS_MAX;
			return core::Clamp(value, -1.0f, 1.0f);
		}
	}


	SdlGamepadReader::~SdlGamepadReader()
	{
		if (m_initialized == false) return;

		if (m_gamepad != nullptr) {
			SDL_CloseGamepad(m_gamepad);
		}
		SDL_Quit();
		UnregisterSdlAllocator();
	}


	bool SdlGamepadReader::Initialize(core::Memory& memory)
	{
		RegisterSdlAllocator(memory);

		// ウィンドウの機能も入れると、SDLがWindowsのメッセージを汲み始め、PeekMessageWと取り合うため、パッドだけにする
		if (SDL_Init(SDL_INIT_GAMEPAD) == false) {
			core::LogError(L"SDLのパッドの機能の初期化に失敗しました。");
			return false;
		}

		m_initialized = true;
		return true;
	}


	GamepadState SdlGamepadReader::Read()
	{
		UpdateConnection();

		GamepadState state;
		if (m_gamepad == nullptr) return state;

		for (int buttonIndex = 0; buttonIndex < enGamepadButton_Num; buttonIndex++) {
			state.buttons[buttonIndex] = SDL_GetGamepadButton(m_gamepad, BUTTON_TABLE[buttonIndex]);
		}

		for (int stickIndex = 0; stickIndex < enGamepadStick_Num; stickIndex++)
		{
			// SDLは下が+のため、エンジンの座標に合わせて上を+に直す
			const core::Vector2 stick{
				ReadAxis(m_gamepad, STICK_TABLE[stickIndex].horizontal),
				-ReadAxis(m_gamepad, STICK_TABLE[stickIndex].vertical),
			};
			state.sticks[stickIndex] = ApplyRadialDeadZone(stick);
		}

		return state;
	}


	void SdlGamepadReader::UpdateConnection()
	{
		// 起動前から挿さっているパッドも、最初の呼び出しでADDEDとして届く
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
				if (m_gamepad == nullptr) {
					m_gamepad = SDL_OpenGamepad(event.gdevice.which);
				}
			}
			else if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
				if (m_gamepad != nullptr && event.gdevice.which == SDL_GetGamepadID(m_gamepad)) {
					SDL_CloseGamepad(m_gamepad);
					m_gamepad = nullptr;
					OpenFirstGamepad();
				}
			}
		}
	}


	void SdlGamepadReader::OpenFirstGamepad()
	{
		int count = 0;
		SDL_JoystickID* gamepadIds = SDL_GetGamepads(&count);
		if (gamepadIds == nullptr) return;

		if (count > 0) {
			m_gamepad = SDL_OpenGamepad(gamepadIds[0]);
		}

		SDL_free(gamepadIds);
	}
} // namespace fangEngine::input
