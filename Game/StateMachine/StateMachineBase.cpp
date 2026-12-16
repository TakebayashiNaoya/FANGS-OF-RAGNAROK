/**
 * @file StateMachineBase.cpp
 * @brief ステートとステートマシンの基底クラスの実装
 */
#include "StateMachineBase.h"


namespace game
{
	IState::IState(StateMachineBase& owner, std::uint32_t stateId)
	{
		owner.AddState(stateId, *this);
	}
} // namespace game
