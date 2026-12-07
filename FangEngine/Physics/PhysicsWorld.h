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


namespace fangEngine::physics
{
	class CharacterMover;


	// 層はエンジンでは番号だけ。名前はゲームが決める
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
		float         distance = 0.0f; // 始点から当たった位置まで(m)
		core::Vector3 position{};
		core::Vector3 normal{};        // 当たった面の外向き。長さ1
		BodyId        body{};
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

		// 書かなかった組は当たらない
		void SetLayersCollide(std::uint8_t layerA, std::uint8_t layerB, bool collide);
		bool GetLayersCollide(std::uint8_t layerA, std::uint8_t layerB) const;

		// positionは中心、sizeは全幅。動かない本体を作る
		BodyId CreateBox(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& size);
		// 無効なIDは何もしない
		void Destroy(BodyId body);
		bool IsValid(BodyId body) const;

		// 三角形の頂点の並びはモデルと同じ(表から見て時計回り)。動かない本体を作る
		BodyId CreateMesh(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices);

		// heightは半球を含めた全高、positionは足元
		std::unique_ptr<CharacterMover> CreateCharacterMover(std::uint8_t layer, float radius, float height, const core::Vector3& position);

		bool Raycast(const core::Vector3& start, const core::Vector3& direction, float maxDistance, std::uint8_t layer, HitResult& result) const;
		bool RaycastBetween(const core::Vector3& start, const core::Vector3& end, std::uint8_t layer, HitResult& result) const;

		// 進めた回数(0〜2)を返す
		int StepFixed(float deltaTime);


	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl;

		float m_accumulator = 0.0f; // まだ進めていない秒数
	};
} // namespace fangEngine::physics
