/**
 * @file UILayoutBuilder.h
 * @brief 読んだレイアウトから、UIObjectの階層を組む関数
 */
#pragma once


namespace fangEngine::resource
{
	class UILayout;
}


namespace fangEngine::ui
{
	class UIScreen;


	/**
	 * @brief レイアウトの階層を、画面の直下から組む
	 */
	void BuildUIObjectTree(const resource::UILayout& layout, UIScreen& screen);
} // namespace fangEngine::ui
