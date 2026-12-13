/**
 * @file StateMachineBase.h
 * @brief ステートマシンの基底クラス
 */
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include "Core/Log.h"
#include "Core/Noncopyable.h"
#include "IState.h"


namespace game
{
	/**
	 * @brief ステートマシンの基底クラス
	 * @details ステートは派生クラスがメンバで持ち、番号と組にしてAddStateで登録する。
	 */
	class StateMachineBase : private fangEngine::core::Noncopyable
	{
	public:
		static constexpr std::uint32_t MAX_STATE_COUNT = 16;


	public:
		virtual ~StateMachineBase() = default;

		/**
		 * @brief 今のステートを更新し、替わるなら替える
		 * @details 今のフレームの動きを使い切ってから替えるため、更新を先にする。
		 */
		void Update()
		{
			GetCurrentState().Update();

			const std::optional<std::uint32_t> changeStateId = GetChangeState();
			if (changeStateId.has_value()) {
				ChangeState(*changeStateId);
			}
		}

		bool IsEqualCurrentState(std::uint32_t stateId) const { return m_currentStateId == stateId; }
		std::uint32_t GetCurrentStateId() const { return m_currentStateId; }

		/** @brief 1つ前のステートの番号。まだないときはMAX_STATE_COUNT */
		std::uint32_t GetPreviousStateId() const { return m_previousStateId; }


	protected:
		StateMachineBase() = default;

		void AddState(std::uint32_t stateId, IState& state)
		{
			if (stateId >= MAX_STATE_COUNT) fangEngine::core::Fatal(L"ステートの番号が大きすぎます");
			if (m_states[stateId] != nullptr) fangEngine::core::Fatal(L"ステートの番号が重なっています");
			m_states[stateId] = &state;
		}

		/**
		 * @brief 今のステートを抜けて、次のステートに入る
		 * @details 今と同じ番号でも抜けて入り直す。攻撃から攻撃へつなぐため。
		 */
		void ChangeState(std::uint32_t stateId)
		{
			if (stateId >= MAX_STATE_COUNT || m_states[stateId] == nullptr) fangEngine::core::Fatal(L"登録していないステートに替えようとしました");

			if (m_currentStateId != MAX_STATE_COUNT) {
				m_states[m_currentStateId]->Exit();
			}
			m_previousStateId = m_currentStateId;
			m_currentStateId  = stateId;
			m_states[m_currentStateId]->Enter();
		}

		IState& GetCurrentState()
		{
			if (m_currentStateId == MAX_STATE_COUNT) fangEngine::core::Fatal(L"ChangeStateの前にステートを使おうとしました");
			return *m_states[m_currentStateId];
		}

		/** @brief 替える先のステートの番号。替えないなら空 */
		virtual std::optional<std::uint32_t> GetChangeState() = 0;


	private:
		std::array<IState*, MAX_STATE_COUNT>	m_states{}; // 番号を添字にした表。登録のない所はnullptr
		std::uint32_t							m_currentStateId  = MAX_STATE_COUNT;
		std::uint32_t							m_previousStateId = MAX_STATE_COUNT;
	};
} // namespace game
