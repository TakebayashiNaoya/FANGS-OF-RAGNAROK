/**
 * @file UIContext.h
 * @brief UI全体の入口。画面の開け閉めと、描くQuadの収集を毎フレーム回す
 */
#pragma once
#include <filesystem>
#include <utility>

#include "Core/Noncopyable.h"

#include "Resource/ResourceManager.h"
#include "Resource/UI/UILayout.h"
#include "Layout/UILayoutBuilder.h"
#include "Screen/UIScreenManager.h"
#include "Render/UI/UIDrawList.h"


namespace fangEngine::ui
{
	/**
	 * @brief UI全体の入口
	 * 持ち主: Application
	 * 持つもの: UIScreenManager、render::UIDrawList
	 */
	class UIContext : private core::Noncopyable
	{
	public:
		/**
		 * @param resourceManager レイアウトを引く口
		 */
		UIContext(core::Memory& memory, const resource::ResourceManager& resourceManager);

		/**
		 * @brief 画面を作り、読んであるレイアウトから階層を組んで足す。まだ開かない
		 * @param layoutPath 先に読んでおいた.layout.jsonのパス
		 */
		template <typename T, typename... Args> T& AddUIScreen(const std::filesystem::path& layoutPath, Args&&... args);

		/**
		 * @brief 予約した開く・閉じるを反映し、開いている画面を更新して、描くQuadを集め直す
		 */
		void Update(float backBufferWidth, float backBufferHeight);

		UIScreenManager& Screens() { return m_screens; }
		const render::UIDrawList& GetDrawList() const { return m_drawList; }

		/** @brief いちばん手前の画面がゲームの入力を止めるか */
		bool IsCapturingInput() const { return m_screens.IsCapturingInput(); }


	private:
		/** @brief 開いている画面のRectを、描き先の大きさから出し直す */
		void UpdateRects(float backBufferWidth, float backBufferHeight);


	private:
		const resource::ResourceManager&	m_resourceManager;

		// 管理対象
		UIScreenManager		m_screens;
		render::UIDrawList	m_drawList;
	};


	template <typename T, typename... Args> T& UIContext::AddUIScreen(const std::filesystem::path& layoutPath, Args&&... args)
	{
		const resource::UILayout& layout = m_resourceManager.GetUILayout(layoutPath);
		T& screen = m_screens.AddUIScreen<T>(std::forward<Args>(args)...);
		BuildUIObjectTree(layout, screen);
		screen.OnCreate();
		return screen;
	}
} // namespace fangEngine::ui
