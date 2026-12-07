/**
 * @file GameTime.h
 * @brief ゲームの時間を管理するクラス
 */
#pragma once
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	/**
	 * @brief ゲームの時間を管理するクラス
	 */
	class GameTime : private core::Noncopyable
	{
	public:
		static GameTime& GetInstance()
		{
			static GameTime instance;
			return instance;
		}
		void SetDeltaTime(float deltaTime) { m_deltaTime = deltaTime; }
		float GetDeltaTime() const { return m_deltaTime; }


	private:
		GameTime() = default; // シングルトン

		float m_deltaTime = 0.0f; // 前フレームからの経過時間
	};
} // namespace fangEngine::core
