/**
 * @file RenderScene.h
 * @brief 描く物の一覧
 */
#pragma once
#include <cstdint>
#include <memory>
#include "Core/Memory/SlotPool.h"
#include "Core/Noncopyable.h"
#include "Core/Math/Matrix.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::render
{
	// 前方宣言
	class Model;
	class ModelRender;


	using ProxyId = std::uint32_t;


	/**
	 * @brief 一覧の1枠。描くモデルとワールド行列の組
	 */
	struct ModelProxy
	{
		const Model* model = nullptr;
		core::Matrix world{};
	};


	/**
	 * @brief 描く物の一覧
	 */
	class RenderScene : private core::Noncopyable
	{
	public:
		static constexpr ProxyId MAX_PROXY_COUNT  = 256;
		static constexpr ProxyId INVALID_PROXY_ID = core::IdAllocator<MAX_PROXY_COUNT>::INVALID_ID;

		using ProxyPool = core::SlotPool<ModelProxy, MAX_PROXY_COUNT>;

		explicit RenderScene(core::Memory& memory)
			: m_memory(memory)
			, m_proxies(memory, core::enMemoryCategory_Render, "RenderScene") {}

		/**
		 * @brief モデルを一覧に載せ、動かすための部品を返す
		 * @details 部品が壊れると一覧から外れる。枠が足りなければnullptrを返す。
		 */
		std::unique_ptr<ModelRender> CreateModelRender(const Model& model, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale = core::Vector3::ONE);

		const ProxyPool& GetProxies() const { return m_proxies; }


	private:
		/** @brief 空いている枠にモデルを登録する */
		ProxyId AddProxy(const Model& model, const core::Matrix& world);

		/** @brief 枠を空ける */
		void RemoveProxy(ProxyId proxyId);

		/** @brief ワールド行列を書き換える */
		void UpdateTransform(ProxyId proxyId, const core::Matrix& world);


	private:
		core::Memory& m_memory;
		ProxyPool     m_proxies;

		friend class ModelRender; // 自分の枠を書き換えて空けるため
	};
} // namespace fangEngine::render
