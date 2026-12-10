/**
 * @file Room.h
 * @brief 床1枚と壁4枚の箱で作った部屋
 */
#pragma once
#include <array>
#include <cstddef>
#include <memory>
#include "GameObject/IGameObject.h"
#include "Physics/Collider.h"
#include "Render/Scene/ModelRender.h"


namespace game
{
	/**
	 * @brief 床1枚と壁4枚の箱で作った部屋。床の上面がy=0で、内側は原点を真ん中にした20m四方
	 */
	class Room : public fangEngine::gameObject::IGameObject
	{
	protected:
		void Start() override final;


	private:
		static constexpr std::size_t BOX_COUNT = 5;


	private:
		std::array<std::unique_ptr<fangEngine::physics::Collider>, BOX_COUNT>	m_colliders;
		std::array<std::unique_ptr<fangEngine::render::ModelRender>, BOX_COUNT>	m_modelRenders;
	};
} // namespace game
