/**
 * @file UIScreenManager.h
 * @brief UIの画面を持ち、開いている画面を重なる順に並べるクラス
 */
#pragma once
#include <memory>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>

#include "Core/Log.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"

#include "UIScreen.h"


namespace fangEngine::ui
{
	/**
	 * @brief UIの画面を持ち、開いている画面を重なる順に並べる
	 * 持ち主: UIContext
	 * 持つもの: UIScreen
	 */
	class UIScreenManager : private core::Noncopyable
	{
	public:
		explicit UIScreenManager(core::Memory& memory);
		~UIScreenManager();

		/** @brief 画面を作って足す。まだ開かない */
		template <typename T, typename... Args> T& AddUIScreen(Args&&... args);

		/**
		 * @brief 足した画面を探す
		 */
		template <typename T> T& FindUIScreen() const;

		/**
		 * @brief 開く・閉じるの予約
		 */
		template <typename T> void Open() { m_pendingOperations.push_back({ enScreenOperation_Open, &FindUIScreen<T>() }); }
		template <typename T> void Close() { m_pendingOperations.push_back({ enScreenOperation_Close, &FindUIScreen<T>() }); }

		/**
		 * @brief 予約した開く・閉じるを、予約した順に反映する
		 */
		void ApplyPendingOperations();

		/** @brief 開いている画面。奥から手前の順 */
		const core::Vector<UIScreen*>& GetOpenScreens() const { return m_openScreens; }

		/** @brief いちばん手前の画面がゲームの入力を止めるか。何も開いていなければfalse */
		bool IsCapturingInput() const;


	private:
		enum EnScreenOperation
		{
			enScreenOperation_Open,
			enScreenOperation_Close,
		};

		struct PendingOperation
		{
			EnScreenOperation	operation;
			UIScreen*			screen;
		};

		template <typename T> T* SearchUIScreen() const; // なければnullptr
		void CheckSortOrder(const UIScreen& screen) const;
		bool IsOpen(const UIScreen& screen) const;
		void OpenNow(UIScreen& screen);
		void CloseNow(UIScreen& screen);


	private:
		core::Memory&	m_memory;

		// 管理対象
		core::Vector<std::unique_ptr<UIScreen>>	m_screens;

		core::Vector<UIScreen*>			m_openScreens;			// 奥から手前の順
		core::Vector<PendingOperation>	m_pendingOperations;	// 次に反映する予約
		core::Vector<PendingOperation>	m_applyingOperations;	// 毎回確保しないよう、入れ替えて使い回す
	};


	template <typename T, typename... Args> T& UIScreenManager::AddUIScreen(Args&&... args)
	{
		static_assert(std::is_base_of_v<UIScreen, T>, "UIScreenの派生クラスを指定してください");

		// 同じ型を2つ足すと、FindUIScreenでどちらを引くか決まらない
		if (SearchUIScreen<T>() != nullptr) {
			const std::string name = typeid(T).name();
			const std::wstring text = L"同じ画面を2回足しています: " + std::wstring(name.begin(), name.end());
			core::Fatal(text.c_str());
		}

		std::unique_ptr<UIScreen> screen(new (m_memory, core::enMemoryCategory_Other, "UI") T(m_memory, std::forward<Args>(args)...));
		CheckSortOrder(*screen);
		T* ptr = static_cast<T*>(screen.get());
		m_screens.push_back(std::move(screen));
		return *ptr;
	}


	template <typename T> T& UIScreenManager::FindUIScreen() const
	{
		T* found = SearchUIScreen<T>();
		if (found == nullptr) {
			const std::string name = typeid(T).name();
			const std::wstring text = L"足していない画面です: " + std::wstring(name.begin(), name.end());
			core::Fatal(text.c_str());
		}
		return *found;
	}


	template <typename T> T* UIScreenManager::SearchUIScreen() const
	{
		static_assert(std::is_base_of_v<UIScreen, T>, "UIScreenの派生クラスを指定してください");
		for (const std::unique_ptr<UIScreen>& screen : m_screens) {
			if (T* found = dynamic_cast<T*>(screen.get())) return found;
		}
		return nullptr;
	}
} // namespace fangEngine::ui
