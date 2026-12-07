/**
 * @file Room.h
 * @brief 床1枚と壁4枚の箱で作った部屋
 */
#pragma once
#include <array>
#include "GameObject/IGameObject.h"
#include "Physics/ColliderOwner.h"
#include "Render/ModelRender.h"


namespace game
{
	/**
	 * @brief 床1枚と壁4枚の箱で作った部屋
	 * @details 床の上面がy=0で、内側は原点を真ん中にした20m四方。
	 */
	class Room : public fangEngine::gameObject::IGameObject
	{
	protected:
		void Awake() override;
		void Start() override;


	private:
		static constexpr size_t BOX_COUNT = 5;


	private:
		std::array<fangEngine::physics::ColliderOwner, BOX_COUNT> m_colliders;
		std::array<fangEngine::render::ModelRender, BOX_COUNT>    m_modelRenders;
	};
} // namespace game
