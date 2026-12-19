/**
 * @file IGameObject.h
 * @brief ゲームオブジェクトのインターフェース
 */
#pragma once
#include <cassert>
#include <cstdint>
#include <string>
#include <nlohmann/json_fwd.hpp>
#include "Core/Math/Vector.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"
#include "UpdateGroup.h"


namespace fangEngine::animation
{
	class AnimationSystem;
} // namespace fangEngine::animation


namespace fangEngine::physics
{
	class PhysicsWorld;
} // namespace fangEngine::physics


namespace fangEngine::render
{
	class RenderScene;
} // namespace fangEngine::render


namespace fangEngine::resource
{
	class ResourceManager;
} // namespace fangEngine::resource


namespace fangEngine::gameObject
{
	// 前方宣言
	class GameObjectManager;
	template <typename T> class ObjectRef;


	/**
	 * @brief Awakeに渡す、置くたびに変わる値
	 */
	struct AwakeParameter
	{
		core::Vector3         position;   // .level.jsonのtransform.position
		const nlohmann::json& parameters; // .level.jsonのparams。CreateObjectで作ったときは空
	};


	/**
	 * @brief ゲームオブジェクトのインターフェース
	 */
	class IGameObject : public core::MemoryObject, private core::Noncopyable
	{
	public:
		virtual ~IGameObject() = default;

		virtual EnUpdateGroup GetUpdateGroup() const { return EnUpdateGroup::enUpdateGroup_Gameplay; }
		bool IsDestroyRequested() const { return m_isDestroyRequested; }

		/** @brief 名前を返す。なければ空 */
		const std::string& GetName() const { return m_name; }


	protected:
		// Awakeはロードのジョブから呼ばれるため、自分の中のことだけをする
		virtual void Awake([[maybe_unused]] const AwakeParameter& awakeParameter) {}
		virtual void Start() {}
		virtual void Update() {}
		virtual void OnDestroy() {}

		// Awakeより前に入るが、他のオブジェクトに触るのはStartから
		physics::PhysicsWorld& GetPhysicsWorld() const { return *m_physicsWorld; }
		render::RenderScene& GetRenderScene() const { return *m_renderScene; }
		const resource::ResourceManager& GetResourceManager() const { return *m_resourceManager; }
		animation::AnimationSystem& GetAnimationSystem() const { return *m_animationSystem; }

		// 登録はAwakeの後のため、Startから使える
		GameObjectManager& GetGameObjectManager() const
		{
			assert(m_gameObjectManager != nullptr);
			return *m_gameObjectManager;
		}


	private:
		// GameObjectManagerがAwakeの前に入れる
		physics::PhysicsWorld*           m_physicsWorld    = nullptr;
		render::RenderScene*             m_renderScene     = nullptr;
		const resource::ResourceManager* m_resourceManager = nullptr;
		animation::AnimationSystem*      m_animationSystem = nullptr;

		// GameObjectManagerが登録のときに入れる
		GameObjectManager* m_gameObjectManager = nullptr;
		std::uint32_t      m_index             = 0; // GameObjectManagerの枠の番号
		std::uint32_t      m_generation        = 0; // 枠を使い回した回数。ObjectRefが古い参照を見分ける
		std::string        m_name;

		bool m_isDestroyRequested = false; // 破棄要求が出ているかどうか

		friend class GameObjectManager; // GameObjectManagerからのみアクセス可能
		template <typename T> friend class ObjectRef;
	};
} // namespace fangEngine::gameObject
