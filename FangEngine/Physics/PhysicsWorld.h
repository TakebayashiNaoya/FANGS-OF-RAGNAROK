/**
 * @file PhysicsWorld.h
 * @brief PhysicsWorldを持ち、固定ステップで進めるクラス。
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include "Core/Math/Quaternion.h"
#include "Core/Math/Vector.h"
#include "Core/Noncopyable.h"


namespace fangEngine::core
{
	class Memory;
} // namespace fangEngine::core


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
	class Collider;


	// 当たり判定のレイヤーはエンジンでは番号だけ。名前はゲーム側で決める。
	constexpr size_t MAX_COLLISION_LAYERS = 32;

	// Infiniteの問い合わせで撃つ長さ。
	// 長さの2乗がfloatからあふれる1.8e19mより4桁小さくした。
	constexpr float INFINITE_QUERY_DISTANCE = 1.0e15f;

	// コライダーやMoverのボディを指す番号。
	struct BodyId
	{
		static constexpr std::uint32_t INVALID_VALUE = 0xffffffff;

		std::uint32_t value = INVALID_VALUE;
	};


	// レイ・スイープ・重なりの結果。
	struct HitResult
	{
		float                    distance = 0.0f;		// 始点から当たった所までの距離
		core::Vector3            position{};			// 当たった座標
		core::Vector3            normal{};				// レイは面の法線、スイープで角や辺に当たると角からコライダーの中心への向き。
		BodyId                   body{};				// 当たったコライダーのID
		gameObject::IGameObject* owner    = nullptr;	// CharacterMoverに渡した持ち主。壁や箱はnullptr。
	};


	/**
	 * @brief JoltのPhysicsWorldを持ち、60Hzの固定ステップで進めるクラス。
	 */
	class PhysicsWorld : private core::Noncopyable
	{
		friend class CharacterMover;
		friend class Collider;


	public:
		/**
		 * @brief Joltの確保をmemoryに通す。
		 * @details 世界をいくつ作っても、同じmemoryを渡す。
		 */
		explicit PhysicsWorld(core::Memory& memory);
		~PhysicsWorld();

		/**
		 * @brief 2つのレイヤーが衝突するかどうか設定・取得。
		 */
		void SetLayersCollide(std::uint8_t layerA, std::uint8_t layerB, bool collide);
		bool GetLayersCollide(std::uint8_t layerA, std::uint8_t layerB) const;

		/**
		 * @brief 静的な当たり判定を作る。
		 * @return 作られたらstd::unique_ptr<Collider>、作れなければnullptr。
		 */
		std::unique_ptr<Collider> CreateStaticBox(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& size);
		std::unique_ptr<Collider> CreateStaticSphere(std::uint8_t layer, const core::Vector3& position, float radius);
		// 何も止めない球。攻撃の当たりに使う。普通の球だと、相手のCharacterMoverが壁として止まるため。
		std::unique_ptr<Collider> CreateStaticSensorSphere(std::uint8_t layer, const core::Vector3& position, float radius);
		// 2つの点は、両端の半球の中心。
		std::unique_ptr<Collider> CreateStaticCapsule(std::uint8_t layer, const core::Vector3& pointA, const core::Vector3& pointB, float radius);
		// 位置は中心、高さは半球を含めた全高。回転しなければ立てて置く。
		std::unique_ptr<Collider> CreateStaticCapsule(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, float radius, float height);
		std::unique_ptr<Collider> CreateStaticMesh(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices);

		/**
		 * @brief 当たり判定がまだ存在するかどうか。消したあとの番号は、同じ枠に作り直されてもfalseを返す。
		 */
		bool IsValid(BodyId body) const;

		/**
		 * @brief レイキャスト。
		 * @param layer			レイのレイヤー
		 * @param ignoredBody	当たってもすり抜けるコライダーのID（自分の体の中から撃つときに渡す。既定は何もすり抜けない）。
		 * @details 返り値は「std::optional<HitResult>」のため「const auto」で受け取るのを推奨。
		 */
		std::optional<HitResult> RaycastDistance(const core::Vector3& start, const core::Vector3& direction, float maxDistance, std::uint8_t layer, BodyId ignoredBody = BodyId{}) const;
		std::optional<HitResult> RaycastInfinite(const core::Vector3& start, const core::Vector3& direction, std::uint8_t layer, BodyId ignoredBody = BodyId{}) const;
		std::optional<HitResult> RaycastBetween(const core::Vector3& start, const core::Vector3& end, std::uint8_t layer, BodyId ignoredBody = BodyId{}) const;

		/**
		 * @brief 固定ステップで進める。
		 */
		int StepFixed(float deltaTime);

		/**
		 * @brief コライダーの形を線で積む。
		 */
		void DrawDebug(render::DebugLineRenderer& lines, const core::Vector3& cameraPosition) const;

		/**
		 * @brief キャラクタームーバー。
		 */
		std::unique_ptr<CharacterMover> CreateCharacterMover(std::uint8_t layer, gameObject::IGameObject* owner, float radius, float height, const core::Vector3& position);


	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl;

		float m_accumulator = 0.0f; // まだ進めていない秒数
	};
} // namespace fangEngine::physics
