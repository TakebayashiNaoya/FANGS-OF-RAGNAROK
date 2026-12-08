/**
 * @file Room.h
 * @brief 床1枚と壁4枚の箱で作った部屋
 */
#pragma once
#include <array>
#include <cstddef>
#include "GameObject/IGameObject.h"
#include "Physics/PhysicsWorld.h"
#include "Render/ModelRender.h"


namespace game
{
	/**
	 * @brief 床1枚と壁4枚の箱で作った部屋。床の上面がy=0で、内側は原点を真ん中にした20m四方
	 */
	class Room : public fangEngine::gameObject::IGameObject
	{
	public:
		~Room() override;


	protected:
		void Awake() override final;
		void Start() override final;


	private:
		static constexpr std::size_t BOX_COUNT = 5;


	private:
		std::array<fangEngine::physics::BodyId, BOX_COUNT>		m_bodies;
		std::array<fangEngine::render::ModelRender, BOX_COUNT>	m_modelRenders;
	};
} // namespace game
