/**
 * @file Character.h
 * @brief プレイヤーと敵に共通のキャラクター
 */
#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "GameObject/IGameObject.h"
#include "Physics/CharacterMover.h"
#include "Render/ModelRender.h"
#include "CharacterCommand.h"
#include "ICharacterController.h"


namespace game
{
	/**
	 * @brief プレイヤーと敵に共通のキャラクター
	 * @details 読むのはCharacterCommandだけで、誰が操作しているかは知らない。
	 *          プレイヤーか敵かは作るときに渡すControllerで、見た目は派生クラス(Wolfなど)で決める。
	 */
	class Character : public fangEngine::gameObject::IGameObject
	{
	public:
		const fangEngine::core::Vector3& GetPosition() const { return m_mover.GetPosition(); } // 足元


	protected:
		/**
		 * @param controller 操作する役
		 * @param modelFilePath 作業フォルダから見た.fmodelのパス
		 * @param capsuleHeight 半球を含めた全高
		 */
		Character(std::unique_ptr<ICharacterController> controller, const std::filesystem::path& modelFilePath,
			std::uint8_t layer, float capsuleRadius, float capsuleHeight);

		void Awake() override;
		void Start() override;
		void Update() override;


	private:
		std::unique_ptr<ICharacterController> m_controller;
		CharacterCommand                      m_command{};
		std::filesystem::path                 m_modelFilePath;
		fangEngine::render::ModelRender       m_modelRender;
		fangEngine::core::Quaternion          m_rotation{};
		fangEngine::physics::CharacterMover   m_mover;
	};
} // namespace game
