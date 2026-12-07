/**
 * @file CharacterMover.cpp
 * @brief カプセルを動かす処理と、PhysicsWorld::CreateCharacterMoverの実装
 */
#include "CharacterMover.h"
#include "Physics/PhysicsWorld.h"
#include "Physics/PhysicsWorldImpl.h"
#include <Jolt/Physics/Character/CharacterVirtual.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <vector>
#include "Core/Log.h"


namespace fangEngine::physics
{
	struct CharacterMover::Impl
	{
		PhysicsWorld::Impl&                world;
		JPH::Ref<JPH::CharacterVirtual>    character;
		JPH::ObjectLayer                   layer = 0;
	};


	std::unique_ptr<CharacterMover> PhysicsWorld::CreateCharacterMover(std::uint8_t layer, float radius, float height, const core::Vector3& position)
	{
		if (IsValidLayer(layer) == false) return nullptr;
		// Joltのカプセルは円柱の部分が0だと作れないため、全高は直径より大きくする
		if (radius <= 0.0f || height <= radius * 2.0f) {
			core::LogError(L"カプセルの半径は0より大きく、全高は直径より大きくしてください。");
			return nullptr;
		}

		// Joltのカプセルは中心が原点のため、全高の半分だけ上げて足元を原点にする
		const JPH::RotatedTranslatedShapeSettings shape(
			JPH::Vec3(0.0f, height * 0.5f, 0.0f),
			JPH::Quat::sIdentity(),
			new JPH::CapsuleShape(height * 0.5f - radius, radius)
		);
		shape.SetEmbedded();

		JPH::CharacterVirtualSettings settings;
		settings.SetEmbedded();
		settings.mShape = shape.Create().Get();
		// 下の半球の中心より下で触れた物だけを床として扱う
		settings.mSupportingVolume = JPH::Plane(JPH::Vec3::sAxisY(), -radius);

		auto impl = std::make_unique<CharacterMover::Impl>(CharacterMover::Impl{
			*m_impl,
			new JPH::CharacterVirtual(&settings, ToJoltVector(position), JPH::Quat::sIdentity(), &m_impl->physicsSystem),
			layer
		});
		m_impl->characters.push_back(impl->character.GetPtr());
		return std::unique_ptr<CharacterMover>(new CharacterMover(std::move(impl), position));
	}


	CharacterMover::CharacterMover(std::unique_ptr<Impl> impl, const core::Vector3& position)
		: m_impl(std::move(impl))
		, m_position(position)
	{
	}


	CharacterMover::~CharacterMover()
	{
		std::erase(m_impl->world.characters, m_impl->character.GetPtr());
	}


	void CharacterMover::Move(const core::Vector3& desiredVelocity, float deltaTime)
	{
		JPH::CharacterVirtual& character = *m_impl->character;
		JPH::PhysicsSystem& physicsSystem = m_impl->world.physicsSystem;
		const JPH::Vec3 gravity = physicsSystem.GetGravity();

		// 接地中は地面に合わせ、空中は落ちる速さを引き継ぐ
		JPH::Vec3 velocity = character.GetGroundState() == JPH::CharacterBase::EGroundState::OnGround
			? character.GetGroundVelocity()
			: JPH::Vec3(0.0f, character.GetLinearVelocity().GetY(), 0.0f);
		velocity += gravity * deltaTime;
		velocity += JPH::Vec3(desiredVelocity.x, 0.0f, desiredVelocity.z);
		character.SetLinearVelocity(velocity);

		character.ExtendedUpdate(
			deltaTime,
			gravity,
			JPH::CharacterVirtual::ExtendedUpdateSettings{},
			physicsSystem.GetDefaultBroadPhaseLayerFilter(m_impl->layer),
			physicsSystem.GetDefaultLayerFilter(m_impl->layer),
			JPH::BodyFilter{},
			JPH::ShapeFilter{},
			m_impl->world.temporaryAllocator
		);
		m_position = ToVector3(character.GetPosition());
	}


	bool CharacterMover::IsOnGround() const
	{
		return m_impl->character->GetGroundState() == JPH::CharacterBase::EGroundState::OnGround;
	}
} // namespace fangEngine::physics
