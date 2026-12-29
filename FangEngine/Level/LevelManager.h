/**
 * @file LevelManager.h
 * @brief .level.jsonを読み、レベルのゲームオブジェクトをまとめて捨てるクラス
 */
#pragma once
#include <filesystem>
#include <optional>

#include "Core/Noncopyable.h"

#include "LevelJson.h"


namespace fangEngine::gameObject
{
	class GameObjectManager;
} // namespace fangEngine::gameObject


namespace fangEngine::level
{
	/**
	 * @brief .level.jsonを読み、レベルのゲームオブジェクトをまとめて捨てるクラス
	 * @details 物を作るのは、読み終えたデータを受け取ったシーン。LoadとUnloadはシーンからだけ呼ぶ。
	 */
	class LevelManager : private core::Noncopyable
	{
	public:
		explicit LevelManager(gameObject::GameObjectManager& gameObjectManager) : m_gameObjectManager(gameObjectManager) {}

		/** @brief .level.jsonを読む。開けないか壊れていればFatal */
		void Load(const std::filesystem::path& path);

		/** @brief 全部のゲームオブジェクトをその場で消し、読んだ中身を捨てる */
		void Unload();

		/** @brief 読んだ中身。読み終えるまでnullptr */
		const LevelJson* GetLoadedLevel() const { return m_levelJson.has_value() ? &*m_levelJson : nullptr; }


	private:
		gameObject::GameObjectManager& m_gameObjectManager;
		std::optional<LevelJson>       m_levelJson; // Unloadまで持つ
	};
} // namespace fangEngine::level
