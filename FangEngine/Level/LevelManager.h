/**
 * @file LevelManager.h
 * @brief .level.jsonからゲームオブジェクトを作り、まとめて捨てるクラス
 */
#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"


namespace fangEngine::gameObject
{
	class GameObjectManager;
	class GameObjectRegistry;
	class IGameObject;
} // namespace fangEngine::gameObject


namespace fangEngine::level
{
	/**
	 * @brief .level.jsonからゲームオブジェクトを作り、まとめて捨てるクラス
	 * @details 作った物はUpdate(フレームの先頭の同期点)でだけ登録する。
	 * 捨てる物はフレームの最後に消えるため、古い物と新しい物が同じフレームにいない。
	 */
	class LevelManager : private core::Noncopyable
	{
	public:
		LevelManager(core::Memory& memory, gameObject::GameObjectManager& gameObjectManager, const gameObject::GameObjectRegistry& gameObjectRegistry);
		~LevelManager();

		/** @brief 同期点。作り終えた物を登録する */
		void Update();

		/** @brief 読んでAwakeまで呼ぶ。登録は次のUpdate。読んであるか途中ならFatal */
		void Load(const std::filesystem::path& path);

		/** @brief 全部のゲームオブジェクトの破棄を頼む。読んでいなければFatal */
		void Unload();

		/** @brief 登録まで済んだか */
		bool IsLoaded() const { return m_state == EnState::Loaded; }


	private:
		enum class EnState
		{
			Unloaded, // 読んでいない
			Loading,  // 作り終えて、登録を待っている
			Loaded,   // 登録まで済んだ
		};

		// 登録を待つ物
		struct MadeObject
		{
			std::unique_ptr<gameObject::IGameObject> object;
			std::string                              name;
		};


	private:
		gameObject::GameObjectManager&            m_gameObjectManager;
		const gameObject::GameObjectRegistry&     m_gameObjectRegistry;
		core::Vector<MadeObject>                  m_madeObjects;
		EnState                                   m_state = EnState::Unloaded;
	};
} // namespace fangEngine::level
