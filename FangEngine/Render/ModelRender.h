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
	 * @details 持ち主のStartでRenderSceneに登録し、壊れるときに外れる。
	 *          ゲームのコードは置き方を渡すだけで、コマンドリストやパスには触れない。
	 */
	class ModelRender : private core::Noncopyable
	{
	public:
		ModelRender() = default;
		~ModelRender();

		/**
		 * @brief モデルを読む
		 * @param filePath 作業フォルダから見た.fmodelのパス
		 * @return 読めたらtrue
		 */
		bool Initialize(const std::filesystem::path& filePath);

		/**
		 * @brief RenderSceneに登録する
		 * @details 持ち主のStartから呼ぶ。Start前の物が原点に1フレーム映らないようにするため。
		 */
		void Start();

		void SetTransform(const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale = core::Vector3::ONE);


	private:
		const Model* m_model = nullptr;
		core::Matrix m_world{};
		ProxyId      m_proxyId = RenderScene::INVALID_PROXY_ID;
	};
} // namespace fangEngine::render
