/**
 * @file PhysicsWorld.h
 * @brief 物理の世界を持ち、固定ステップで進めるクラス
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include "Core/Noncopyable.h"


namespace fangEngine::physics
{
	// 層はエンジンでは番号だけ。名前はゲームが決める
	constexpr size_t MAX_COLLISION_LAYERS = 32;


	/**
	 * @brief Joltの物理の世界を持ち、60Hzの固定ステップで進めるクラス
	 */
	class PhysicsWorld : private core::Noncopyable
	{
	public:
		PhysicsWorld();
		~PhysicsWorld();

		// 書かなかった組は当たらない
		void SetLayersCollide(std::uint8_t layerA, std::uint8_t layerB, bool collide);
		bool GetLayersCollide(std::uint8_t layerA, std::uint8_t layerB) const;

		// 進めた回数(0〜2)を返す
		int StepFixed(float deltaTime);


	private:
		struct Impl;
		std::unique_ptr<Impl> m_impl;

		float m_accumulator = 0.0f; // まだ進めていない秒数
	};
} // namespace fangEngine::physics
