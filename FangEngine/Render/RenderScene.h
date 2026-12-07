/**
 * @file RenderScene.h
 * @brief 描く物の一覧
 */
#pragma once
#include <array>
#include <cstdint>
#include "Core/Noncopyable.h"
#include "Core/Math/Matrix.h"


namespace fangEngine::render
{
	// 前方宣言
	class Model;


	using ProxyId = std::uint32_t;


	/**
	 * @brief 一覧の1枠。描くモデルとワールド行列の組
	 */
	struct ModelProxy
	{
		const Model* model = nullptr; // nullptrの枠は空き
		core::Matrix world{};
	};


	/**
	 * @brief 描く物の一覧
	 */
	class RenderScene : private core::Noncopyable
	{
	public:
		static constexpr ProxyId MAX_PROXY_COUNT  = 256;
		static constexpr ProxyId INVALID_PROXY_ID = MAX_PROXY_COUNT;

		/** @brief 空いている枠にモデルを登録する */
		ProxyId AddProxy(const Model& model, const core::Matrix& world);

		/** @brief 枠を空ける */
		void RemoveProxy(ProxyId proxyId);

		/** @brief ワールド行列を書き換える */
		void UpdateTransform(ProxyId proxyId, const core::Matrix& world);

		static RenderScene& GetInstance()
		{
			static RenderScene instance;
			return instance;
		}
		const std::array<ModelProxy, MAX_PROXY_COUNT>& GetProxies() const { return m_proxies; }


	private:
		RenderScene() = default;


	private:
		std::array<ModelProxy, MAX_PROXY_COUNT> m_proxies{};
	};
} // namespace fangEngine::render
