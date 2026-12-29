/**
 * @file LoadingScene.h
 * @brief レベルを読み、戦闘の物を作るシーン
 */
#pragma once
#include <filesystem>

#include "Scene/IScene.h"


namespace game
{
	/**
	 * @brief レベルを読み、戦闘の物を作るシーン。作り終えたら戦闘へ替える
	 */
	class LoadingScene : public fangEngine::scene::IScene
	{
	public:
		explicit LoadingScene(const std::filesystem::path& levelFilePath) : m_levelFilePath(levelFilePath) {}


	protected:
		void OnEnter() override;
		void OnUpdate() override;


	private:
		std::filesystem::path m_levelFilePath;
	};
} // namespace game
