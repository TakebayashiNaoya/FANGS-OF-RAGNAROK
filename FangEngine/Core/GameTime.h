/**
 * @file GameTime.h
 * @brief ゲームの時間を管理するクラス
 */
#pragma once
#include <cassert>

#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	/**
	 * @brief ゲームの時間を管理するクラス
	 */
	class GameTime : public core::MemoryObject, private core::Noncopyable
	{
	public:
		// 作るのと壊すのはApplicationだけ
		static void CreateInstance(Memory& memory)
		{
			assert(s_instance == nullptr);
			s_instance = new (memory, enMemoryCategory_Other, "GameTime") GameTime();
		}
		static GameTime& GetInstance()
		{
			assert(s_instance != nullptr);
			return *s_instance;
		}
		static void DeleteInstance()
		{
			delete s_instance;
			s_instance = nullptr;
		}

		void SetDeltaTime(float deltaTime) { m_deltaTime = deltaTime; }
		float GetDeltaTime() const { return m_deltaTime; }


	private:
		GameTime() = default;


	private:
		static inline GameTime* s_instance = nullptr;

		float m_deltaTime = 0.0f; // 前フレームからの経過時間
	};
} // namespace fangEngine::core
