/**
 * @file ModelRender.h
 * @brief GameObjectがモデルを描くための部品
 */
#pragma once
#include <filesystem>
#include "Core/Noncopyable.h"
#include "Core/Math/Matrix.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "RenderScene.h"


namespace fangEngine::render
{
	/**
	 * @brief GameObjectがモデルを描くための部品
	 */
	class ModelRender : private core::Noncopyable
	{
	public:
		ModelRender() = default;
		~ModelRender();
		bool Initialize(const std::filesystem::path& filePath);
		/**
		 * @brief RenderSceneに登録する
		 * Start前の物が原点に映らないため、持ち主のStartから呼ぶ
		 */
		void Start();

		void SetTransform(const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale = core::Vector3::ONE);


	private:
		const Model* m_model = nullptr;
		core::Matrix m_world{};
		ProxyId      m_proxyId = RenderScene::INVALID_PROXY_ID;
	};
} // namespace fangEngine::render
