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

#include "Resource/Model/ModelData.h"
#include "ModelInitData.h"


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


namespace fangEngine::resource
{
	class Model;
} // namespace fangEngine::resource


namespace fangEngine::render
{
	// 前方宣言
	class ModelRender;


	// 描く物の一覧の何番目の枠か
	using RenderObjectId = std::uint32_t;
	// 骨の行列の一覧の何番目の枠か
	using BoneMatricesId = std::uint32_t;


	/**
	 * @brief 一覧の1枠。描くモデルと、物ごとに替えられる描き方の組
	 */
	struct RenderObject
	{
		const resource::Model* model = nullptr;            // 描くモデル
		core::Matrix           world{};                    // 位置・回転・大きさ
		BoneMatricesId         boneMatricesId{};           // 骨の行列の枠。骨のないモデルはINVALID_BONE_MATRICES_ID
		bool                   isForwardRendering = false; // 不透明でもフォワードで描くか
		bool                   isVisible          = true;  // 描くか
		float                  metallicOffset     = 0.0f;  // 金属らしさに足す値。全部のメッシュに同じ値を足す
		float                  roughnessOffset    = 0.0f;  // 表面の粗さに足す値。全部のメッシュに同じ値を足す
	};


	/**
	 * @brief 骨のあるモデル1つ分の、頂点を動かす行列
	 * @details 逆バインド行列と骨のモデルの空間の行列の積。単位行列なら、バインドポーズのまま描く。
	 */
	struct BoneMatrices
	{
		core::Matrix bones[resource::MAX_BONE_COUNT]{};
	};


	/**
	 * @brief 描く物の一覧
	 */
	class RenderScene : private core::Noncopyable
	{
	public:
		// 描く物の一覧
		static constexpr RenderObjectId MAX_RENDER_OBJECT_COUNT  = 256;                                                    // 一度に描けるモデルの数
		static constexpr RenderObjectId INVALID_RENDER_OBJECT_ID = core::IdAllocator<MAX_RENDER_OBJECT_COUNT>::INVALID_ID; // 番号なし（256）
		using RenderObjectPool = core::SlotPool<RenderObject, MAX_RENDER_OBJECT_COUNT>;                                    // 番号の枠にRenderObjectを入れる

		// 骨の行列の一覧
		static constexpr BoneMatricesId MAX_BONE_MATRICES_COUNT  = 64;                                                     // 一度に描ける骨のあるモデルの数
		static constexpr BoneMatricesId INVALID_BONE_MATRICES_ID = core::IdAllocator<MAX_BONE_MATRICES_COUNT>::INVALID_ID; // 番号なし（64）
		using BoneMatricesPool = core::SlotPool<BoneMatrices, MAX_BONE_MATRICES_COUNT>;                                    // 番号の枠にBoneMatricesを入れる


	public:
		explicit RenderScene(core::Memory& memory)
			: m_memory(memory)
			, m_renderObjects(memory, core::enMemoryCategory_Render, "RenderScene")
			, m_boneMatrices(memory, core::enMemoryCategory_Render, "RenderScene") {}

		/**
		 * @brief モデルを一覧に載せ、動かすための部品を返す
		 * @details 部品が壊れると一覧から外れる。骨のあるモデルは骨の行列の枠も取る。枠が足りなければnullptrを返す。
		 * ワールド行列は単位行列で始まるため、作ったあとSetTransformで書く。
		 */
		std::unique_ptr<ModelRender> CreateModelRender(const ModelInitData& initData);

		const RenderObjectPool& GetRenderObjects() const { return m_renderObjects; }
		const BoneMatricesPool& GetBoneMatrices() const { return m_boneMatrices; }


	private:
		/** @brief 空いている枠にモデルを登録する */
		RenderObjectId AddRenderObject(const resource::Model& model, const core::Matrix& world);

		/** @brief 枠を空ける */
		void RemoveRenderObject(RenderObjectId renderObjectId);

		/** @brief ワールド行列を書き換える */
		void UpdateTransform(RenderObjectId renderObjectId, const core::Matrix& world);

		/** @brief 骨の行列を書き換える。渡した数より後ろの骨は前の値のまま残る */
		void UpdateBoneMatrices(RenderObjectId renderObjectId, std::span<const core::Matrix> matrices);

		void UpdateForwardRendering(RenderObjectId renderObjectId, bool isForwardRendering);
		void UpdateVisible(RenderObjectId renderObjectId, bool isVisible);

		void UpdatePbrOffset(RenderObjectId renderObjectId, float metallicOffset, float roughnessOffset);


	private:
		core::Memory&    m_memory;
		RenderObjectPool m_renderObjects; // 描く物の一覧
		BoneMatricesPool m_boneMatrices;  // 骨の行列の一覧

		friend class ModelRender; // 自分の枠を書き換えて空けるため
	};
} // namespace fangEngine::render
