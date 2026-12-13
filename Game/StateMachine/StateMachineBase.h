/**
 * @file StateMachineBase.h
 * @brief ステートとステートマシンの基底クラス
 */
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include "Core/Log.h"
#include "Core/Noncopyable.h"


namespace game
{
	class StateMachineBase;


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


	protected:
		/**
		 * @brief 作られたときに、自分の番号で持ち主のステートマシンへ登録する
		 * @details 登録の書き忘れをなくすため。中身はStateMachineBaseの中を使うため、下に置く。
		 */
		IState(StateMachineBase& owner, std::uint32_t stateId);
	};




	/*************************************************************/


	/**
	 * @brief ステートマシンの基底クラス
	 */
	class StateMachineBase : private fangEngine::core::Noncopyable
	{
		friend class IState;

	public:
		static constexpr std::uint32_t MAX_STATE_COUNT = 16;


	public:
		virtual ~StateMachineBase() = default;

		/**
		 * @brief 今のステートを更新し、替わるなら替える
		 */
		void Update()
		{
			// コンストラクタでは派生のステートがまだ作られていないため、最初のUpdateで始める
			if (m_currentStateId == MAX_STATE_COUNT) {
				Start();
			}

			GetCurrentState().Update();

			const std::optional<std::uint32_t> changeStateId = GetChangeState();
			if (changeStateId.has_value()) {
				ChangeState(*changeStateId);
			}
		}

		/**
		 * @brief 今のステートが指定の番号か
		 */
		bool IsEqualCurrentState(std::uint32_t stateId) const { return m_currentStateId == stateId; }

		/**
		 * @brief 今のステートの番号。 まだないときはMAX_STATE_COUNT
		 */
		std::uint32_t GetCurrentStateId() const { return m_currentStateId; }

		/**
		 * @brief 1つ前のステートの番号。まだないときはMAX_STATE_COUNT
		 */
		std::uint32_t GetPreviousStateId() const { return m_previousStateId; }


	protected:
		/**
		 * @param stateCount	派生が持つステートの数。最初のUpdateで、0からstateCount-1までが全部登録されたかを確かめる
		 */
		explicit StateMachineBase(std::uint32_t stateCount)
			: m_stateCount(stateCount)
		{
			if (stateCount > MAX_STATE_COUNT) fangEngine::core::Fatal(L"ステートの数が多すぎます");
		}

		/**
		 * @brief 今のステートを抜けて、次のステートに入る
		 * @details 連続攻撃もできるように、今と同じ番号でも抜けて入り直す
		 */
		void ChangeState(std::uint32_t stateId)
		{
			if (stateId >= MAX_STATE_COUNT || m_states[stateId] == nullptr) {
				fangEngine::core::Fatal(L"登録していないステートに替えようとしました");
			}

			if (m_currentStateId != MAX_STATE_COUNT) {
				m_states[m_currentStateId]->Exit();
			}
			m_previousStateId = m_currentStateId;
			m_currentStateId  = stateId;
			m_states[m_currentStateId]->Enter();
		}

		/**
		 * @brief 今のステートを返す
		 */
		IState& GetCurrentState()
		{
			if (m_currentStateId == MAX_STATE_COUNT) fangEngine::core::Fatal(L"ChangeStateの前にステートを使おうとしました");
			return *m_states[m_currentStateId];
		}

		/**
		 * @brief 替える先のステートの番号
		 */
		virtual std::optional<std::uint32_t> GetChangeState() = 0;


	private:
		/**
		 * @brief 抜けを確かめてから、最初のステートに入る
		 * @details ステートのメンバを足し忘れたとき、そのステートへ移る瞬間ではなく起動のときに止めるため。
		 */
		void Start()
		{
			for (std::uint32_t checkedStateId = 0; checkedStateId < m_stateCount; ++checkedStateId) {
				if (m_states[checkedStateId] == nullptr) fangEngine::core::Fatal(L"登録していないステートがあります");
			}
			// どのステートマシンも、enumの先頭(0番)を最初のステートにする
			ChangeState(0);
		}

		/**
		 * @brief ステートを追加する
		 * @details IStateのコンストラクタで呼ぶ
		 */
		void AddState(std::uint32_t stateId, IState& state)
		{
			if (stateId >= MAX_STATE_COUNT) fangEngine::core::Fatal(L"ステートの番号が大きすぎます");
			if (m_states[stateId] != nullptr) fangEngine::core::Fatal(L"ステートの番号が重なっています");
			m_states[stateId] = &state;
		}


	private:
		std::array<IState*, MAX_STATE_COUNT>	m_states{}; // Stateの登録表
		std::uint32_t							m_stateCount;
		std::uint32_t							m_currentStateId  = MAX_STATE_COUNT; // 今のステートの番号
		std::uint32_t							m_previousStateId = MAX_STATE_COUNT; // 1つ前のステートの番号
	};


	// StateMachineBaseの中を使うため、IStateのコンストラクタは両方のクラスのあとに置く
	inline IState::IState(StateMachineBase& owner, std::uint32_t stateId)
	{
		owner.AddState(stateId, *this);
	}
} // namespace game
