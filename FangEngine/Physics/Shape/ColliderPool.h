/**
 * @file ColliderPool.h
 * @brief 形ごとの当たりの入れ物
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include "Core/Memory/Array.h"
#include "Core/Noncopyable.h"
#include "Physics/Shape/Collider.h"


namespace fangEngine::physics
{
	/**
	 * @brief 1つの形の当たりを、起動時に確保した枠に置く入れ物
	 * @details 空いた番号を積み上げで持ち、消した枠を使い回す。
	 * 満杯ならnullptrを返すだけで、知らせるのはPhysicsWorldの役目とする。
	 */
	template <typename TCollider>
	class ColliderPool : private core::Noncopyable
	{
	public:
		void Initialize(EnShapeType shapeType, size_t capacity)
		{
			m_shapeType = shapeType;
			m_colliders.Create(capacity);
			m_isUsed.Create(capacity);
			m_freeIndices.Create(capacity);
			for (size_t i = 0; i < capacity; ++i) {
				m_colliders[i].id = ColliderId{ shapeType, static_cast<std::uint32_t>(i) };
				// 0番から使うため、積み上げの上に小さい番号を置く
				m_freeIndices[i] = static_cast<std::uint32_t>(capacity - 1 - i);
			}
			m_freeCount = capacity;
		}

		TCollider* Create()
		{
			if (m_freeCount == 0) return nullptr;

			--m_freeCount;
			const std::uint32_t index = m_freeIndices[m_freeCount];
			m_isUsed[index] = true;
			return &m_colliders[index];
		}

		/**
		 * @brief 使用中の枠だけを消す
		 * @details 使用中でなければ何もしないため、2回消しても空きは1つしか増えない。
		 */
		void Destroy(ColliderId id)
		{
			TCollider* collider = Find(id);
			if (collider == nullptr) return;

			// メッシュの頂点もここで手放すため、中身ごと初めの状態に戻す
			*collider    = TCollider{};
			collider->id = id;
			m_isUsed[id.index] = false;

			m_freeIndices[m_freeCount] = id.index;
			++m_freeCount;
		}

		// 使用中でなければnullptr
		TCollider* Find(ColliderId id) { return const_cast<TCollider*>(static_cast<const ColliderPool&>(*this).Find(id)); }
		const TCollider* Find(ColliderId id) const
		{
			if (id.shapeType != m_shapeType || id.index >= m_colliders.size()) return nullptr;
			if (m_isUsed[id.index] == false) return nullptr;
			return &m_colliders[id.index];
		}

		// 使用中の枠だけを回る
		template <typename TFunction>
		void ForEach(TFunction&& function) const
		{
			for (size_t i = 0; i < m_colliders.size(); ++i) {
				if (m_isUsed[i]) function(m_colliders[i]);
			}
		}

		size_t GetFreeCount() const { return m_freeCount; }


	private:
		EnShapeType                m_shapeType = enShapeType_Num;
		core::Array<TCollider>     m_colliders;
		core::Array<bool>          m_isUsed;
		core::Array<std::uint32_t> m_freeIndices; // 0からm_freeCount-1までが空いた番号
		size_t                     m_freeCount = 0;
	};
} // namespace fangEngine::physics
