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
	 * @details 描く物は一度登録したら外すまで残し、動いたときだけ行列を書き換える。
	 *          枠の番号は、ModelPassが物ごとの定数を書く場所の番号にもなる。
	 *          描く物は全員がここに登録するため、GameTimeと同じくどこからでも取れるようにする。
	 *          GPUの物を持たないため、壊れる順は関係ない。
	 */
	class RenderScene : private core::Noncopyable
	{
	public:
		static RenderScene& GetInstance()
		{
			static RenderScene instance;
			return instance;
		}

		static constexpr ProxyId MAX_PROXY_COUNT  = 256;
		static constexpr ProxyId INVALID_PROXY_ID = MAX_PROXY_COUNT;

		/**
		 * @brief 空いている枠にモデルを登録する
		 * @return 登録した枠の番号。空きがなければINVALID_PROXY_ID
		 */
		ProxyId AddProxy(const Model& model, const core::Matrix& world);

		void RemoveProxy(ProxyId proxyId);
		void UpdateTransform(ProxyId proxyId, const core::Matrix& world);

		const std::array<ModelProxy, MAX_PROXY_COUNT>& GetProxies() const { return m_proxies; }


	private:
		RenderScene() = default;


	private:
		std::array<ModelProxy, MAX_PROXY_COUNT> m_proxies{};
	};
} // namespace fangEngine::render
