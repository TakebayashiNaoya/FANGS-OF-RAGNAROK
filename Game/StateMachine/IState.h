/**
 * @file IState.h
 * @brief ステートの基底クラス
 */
#pragma once


namespace game
{
	/**
	 * @brief ステートの基底クラス
	 */
	class IState
	{
	public:
		virtual ~IState() = default;

		/** @brief ステートに入ったときの処理 */
		virtual void Enter() = 0;

		/** @brief ステートの毎フレームの処理 */
		virtual void Update() = 0;

		/** @brief ステートから出るときの処理 */
		virtual void Exit() = 0;
	};
} // namespace game
