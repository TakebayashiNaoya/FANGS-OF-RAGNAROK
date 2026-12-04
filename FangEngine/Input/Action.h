/**
 * @file Action.h
 * @brief ゲームが読むアクションの番号
 */
#pragma once
#include <cstddef>


namespace fangEngine::input
{
	/**
	 * @brief ゲームが読むアクション
	 * @details ゲームのコードはボタンではなくアクションで読む。
	 * どのボタンをどのアクションにするかは、InputManager.cppの割り当ての表で決める。
	 */
	enum class Action
	{
		Move, // 右と上が+。長さは1以下
		Look, // このフレームに回す角度(ラジアン)。右と上が+
		Attack,
		Roll,
		LockOn,
		Num
	};

	constexpr size_t ACTION_NUM = static_cast<size_t>(Action::Num);
} // namespace fangEngine::input
