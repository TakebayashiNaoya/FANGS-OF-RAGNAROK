/**
 * @file PhysicsWorld.h
 * @brief 物理の世界を持ち、固定ステップで進めるクラス
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "Core/Noncopyable.h"


namespace fangEngine::gameObject
{
	class IGameObject;
} // namespace fangEngine::gameObject


namespace fangEngine::render
{
	class DebugLineRenderer;
} // namespace fangEngine::render


namespace fangEngine::physics
{
	class CharacterMover;


	// 当たり判定のレイヤーはエンジンでは番号だけ。名前はゲームが決める
	constexpr size_t MAX_COLLISION_LAYERS = 32;


	// 世界の中の本体を指す番号。消したあとの番号は、同じ枠に作り直しても無効のまま
	struct BodyId
	{
		static constexpr std::uint32_t INVALID_VALUE = 0xffffffff;

		std::uint32_t value = INVALID_VALUE;
	};


	// レイ・スイープ・重なりの結果
	struct HitResult
	{
		float                    distance = 0.0f;		// 始点から当たった所までの距離
		core::Vector3            position{};			// 当たった座標
		core::Vector3            normal{};				// 当たった面の法線
		BodyId                   body{};				// 当たったコライダーのID
		gameObject::IGameObject* owner    = nullptr;	// CharacterMoverに渡した持ち主。壁や箱はnullptr。
	};


	/**
	 * @brief Joltの物理の世界を持ち、60Hzの固定ステップで進めるクラス
	 */
	class PhysicsWorld : private core::Noncopyable
	{
		friend class CharacterMover;


	public:
		PhysicsWorld();
		~PhysicsWorld();

		/**
		 * @brief 2つのレイヤーが衝突するかどうか設定・取得
		 */
		void SetLayersCollide(std::uint8_t layerA, std::uint8_t layerB, bool collide);
		bool GetLayersCollide(std::uint8_t layerA, std::uint8_t layerB) const;

		/**
		 * @brief 静的な当たり判定を作る
		 */
		BodyId CreateBox(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& size);
		BodyId CreateMesh(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices);

		/** @brief 当たり判定を消す */
		void Destroy(BodyId body);
		/** @brief 当たり判定がまだあるかどうか */
		bool IsValid(BodyId body) const;

		/**
		 * @brief レイキャスト
		 * @param layer			レイのレイヤー
		 * @param result		レイが当たった結果（レイの飛距離、当たった座標、当たった面の法線、当たったコライダーのID、当たったコライダーの所有者）
		 * @param ignoredBody	当たっても飛ばす本体(自分の体の中から撃つときに渡す。既定は何も飛ばさない)
		 */
		bool Raycast(const core::Vector3& start, const core::Vector3& direction, float maxDistance, std::uint8_t layer, HitResult& result, BodyId ignoredBody = BodyId{}) const;
		bool RaycastBetween(const core::Vector3& start, const core::Vector3& end, std::uint8_t layer, HitResult& result, BodyId ignoredBody = BodyId{}) const;

		/**
		 * @brief 固定ステップで進める
		 */
		int StepFixed(float deltaTime);

		/**
		 * @brief 本体の形を線で積む(Debug/Profileだけ)
		 * @param cameraPosition	遠い形ほど粗い線にするために使う
		 */
		void DrawDebug(render::DebugLineRenderer& lines, const core::Vector3& cameraPosition) const;

		/**
		 * @brief キャラクタームーバー
		 */
		std::unique_ptr<CharacterMover> CreateCharacterMover(std::uint8_t layer, gameObject::IGameObject* owner, float radius, float height, const core::Vector3& position);


	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl;

		float m_accumulator = 0.0f; // まだ進めていない秒数
	};
} // namespace fangEngine::physics
