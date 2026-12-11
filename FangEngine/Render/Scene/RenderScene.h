/**
 * @file RenderScene.h
 * @brief 描く物の一覧
 */
#pragma once
#include <cstdint>
#include <memory>
#include <span>
#include "Core/Memory/SlotPool.h"
#include "Core/Noncopyable.h"
#include "Core/Math/Matrix.h"
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "Render/Model/ModelData.h"


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::render
{
	// 前方宣言
	class Model;
	class ModelRender;


	// 描く物の一覧の何番目の枠かを表す番号。ModelRenderが1つずつ持つ
	using ProxyId = std::uint32_t;
	// 骨の行列の一覧の何番目の枠かを表す番号。骨のあるモデルの枠だけが持つ
	using BoneMatricesId = std::uint32_t;


	/**
	 * @brief 一覧の1枠。描くモデルとワールド行列の組
	 */
	struct ModelProxy
	{
		const Model*   model = nullptr;  // 描くモデル。持ち主はResourceManager
		core::Matrix   world{};          // モデルを置く位置・回転・大きさ
		BoneMatricesId boneMatricesId{}; // 骨の行列の枠の番号。骨のないモデルはINVALID_BONE_MATRICES_ID
	};


	/**
	 * @brief 骨のあるモデル1つ分の、頂点を動かす行列
	 * @details 逆バインド行列と骨のモデルの空間の行列の積。単位行列なら、バインドポーズのまま描く。
	 */
	struct BoneMatrices
	{
		core::Matrix bones[MAX_BONE_COUNT]{};
	};


	/**
	 * @brief 描く物の一覧
	 */
	class RenderScene : private core::Noncopyable
	{
	public:
		// 描く物の一覧。ProxyIdの番号の枠にModelProxyを入れる
		// 一度に描けるモデルは256で、枠が取れなかったときはINVALID_PROXY_IDを返す
		static constexpr ProxyId MAX_PROXY_COUNT  = 256;
		static constexpr ProxyId INVALID_PROXY_ID = core::IdAllocator<MAX_PROXY_COUNT>::INVALID_ID;
		using ProxyPool = core::SlotPool<ModelProxy, MAX_PROXY_COUNT>;

		// 骨の行列の一覧。BoneMatricesIdの番号の枠にBoneMatricesを入れる
		// 一度に描ける骨のあるモデルは64で、骨のないモデルはINVALID_BONE_MATRICES_IDを持つ
		static constexpr BoneMatricesId MAX_BONE_MATRICES_COUNT  = 64;
		static constexpr BoneMatricesId INVALID_BONE_MATRICES_ID = core::IdAllocator<MAX_BONE_MATRICES_COUNT>::INVALID_ID;
		using BoneMatricesPool = core::SlotPool<BoneMatrices, MAX_BONE_MATRICES_COUNT>;

		explicit RenderScene(core::Memory& memory)
			: m_memory(memory)
			, m_proxies(memory, core::enMemoryCategory_Render, "RenderScene")
			, m_boneMatrices(memory, core::enMemoryCategory_Render, "RenderScene") {}

		/**
		 * @brief モデルを一覧に載せ、動かすための部品を返す
		 * @details 部品が壊れると一覧から外れる。骨のあるモデルは骨の行列の枠も取る。枠が足りなければnullptrを返す。
		 */
		std::unique_ptr<ModelRender> CreateModelRender(const Model& model, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& scale = core::Vector3::ONE);

		const ProxyPool& GetProxies() const { return m_proxies; }
		const BoneMatricesPool& GetBoneMatrices() const { return m_boneMatrices; }


	private:
		/** @brief 空いている枠にモデルを登録する */
		ProxyId AddProxy(const Model& model, const core::Matrix& world);

		/** @brief 枠を空ける */
		void RemoveProxy(ProxyId proxyId);

		/** @brief ワールド行列を書き換える */
		void UpdateTransform(ProxyId proxyId, const core::Matrix& world);

		/** @brief 骨の行列を書き換える。渡した数より後ろの骨は前の値のまま残る */
		void UpdateBoneMatrices(ProxyId proxyId, std::span<const core::Matrix> matrices);


	private:
		core::Memory&    m_memory;
		ProxyPool        m_proxies;      // 描く物の一覧
		BoneMatricesPool m_boneMatrices; // 骨の行列の一覧。ModelProxyのboneMatricesIdで引く

		friend class ModelRender; // 自分の枠を書き換えて空けるため
	};
} // namespace fangEngine::render
