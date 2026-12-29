/**
 * @file CharacterMover.cpp
 * @brief カプセルを動かす処理と、PhysicsWorld::CreateCharacterMoverの実装。
 */
#include "CharacterMover.h"

#include "Core/Log.h"

#include "Physics/PhysicsWorld.h"
#include "Physics/Jolt/PhysicsWorldImpl.h"
#include "Physics/Jolt/JoltShape.h"
#include "Physics/Jolt/JoltQuery.h"

#include <Jolt/Physics/Character/CharacterVirtual.h>


namespace fangEngine::physics
{
	namespace
	{
		bool IsOnGround(const JPH::CharacterVirtual& character)
		{
			return character.GetGroundState() == JPH::CharacterBase::EGroundState::OnGround;
		}


		// 接地中は地面（動く床など）に合わせ、空中は重力で加速する。
		JPH::Vec3 GetStartVelocity(const JPH::CharacterVirtual& character)
		{
			if (IsOnGround(character)) return character.GetGroundVelocity();
			return JPH::Vec3(0.0f, character.GetLinearVelocity().GetY(), 0.0f);
		}


		// ぶつかった壁や床に沿って滑らせる。
		void MoveAndSlide(JPH::CharacterVirtual& character, JPH::PhysicsSystem& physicsSystem, JPH::TempAllocator& temporaryAllocator, std::uint8_t layer, float deltaTime)
		{
			const QueryFilter filter(physicsSystem, layer);
			character.ExtendedUpdate(
				deltaTime,
				physicsSystem.GetGravity(),
				JPH::CharacterVirtual::ExtendedUpdateSettings{},
				filter.broadPhaseLayerFilter,
				filter.objectLayerFilter,
				filter.bodyFilter,
				JPH::ShapeFilter{},
				temporaryAllocator
			);
		}
	}


	struct CharacterMover::Impl
	{
		JPH_OVERRIDE_NEW_DELETE

		PhysicsWorld::Impl&                world;
		JPH::Ref<JPH::CharacterVirtual>    character;
		std::uint8_t                       layer = 0;
		float                              radius = 0.0f;
	};


	std::unique_ptr<CharacterMover> PhysicsWorld::CreateCharacterMover(std::uint8_t layer, gameObject::IGameObject* owner, float radius, float height, const core::Vector3& position)
	{
		if (IsValidLayer(layer) == false) return nullptr;
		// heightは半球を含めた全高、positionは足元。
		// Joltのカプセルは円柱の部分が0だと作れないため、全高は直径より大きくする。
		if (radius <= 0.0f || height <= radius * 2.0f) {
			core::LogError(L"カプセルの半径は0より大きく、全高は直径より大きくしてください。");
			return nullptr;
		}

		JPH::CharacterVirtualSettings settings;
		settings.SetEmbedded();
		settings.mShape = CreateCapsuleShapeAtFeet(radius, height);
		// 下の半球の中心より下で触れた物だけを床として扱う。
		settings.mSupportingVolume = JPH::Plane(JPH::Vec3::sAxisY(), -radius);
		// CharacterVirtualはレイに当たらないため、同じ形のボディを持たせる。
		settings.mInnerBodyShape = settings.mShape;
		settings.mInnerBodyLayer = layer;

		auto impl = std::make_unique<CharacterMover::Impl>(CharacterMover::Impl{
			*m_impl,
			new JPH::CharacterVirtual(&settings, ToJoltVector(position), JPH::Quat::sIdentity(), ToUserData(owner), &m_impl->physicsSystem),
			layer,
			radius
		});
		return std::unique_ptr<CharacterMover>(new (m_impl->memory, core::enMemoryCategory_Physics, "CharacterMover") CharacterMover(std::move(impl), position));
	}


	CharacterMover::CharacterMover(std::unique_ptr<Impl> impl, const core::Vector3& position)
		: m_impl(std::move(impl))
		, m_position(position)
	{
	}


	CharacterMover::~CharacterMover() = default;


	void CharacterMover::Move(const core::Vector3& desiredVelocity, float deltaTime)
	{
		JPH::CharacterVirtual& character = *m_impl->character;
		PhysicsWorld::Impl& world = m_impl->world;

		JPH::Vec3 velocity = GetStartVelocity(character);
		velocity += world.physicsSystem.GetGravity() * deltaTime;
		velocity += JPH::Vec3(desiredVelocity.x, 0.0f, desiredVelocity.z);
		character.SetLinearVelocity(velocity);

		MoveAndSlide(character, world.physicsSystem, world.temporaryAllocator, m_impl->layer, deltaTime);
		m_position = ToVector3(character.GetPosition());
	}


	void CharacterMover::Teleport(const core::Vector3& position)
	{
		JPH::CharacterVirtual& character = *m_impl->character;
		PhysicsWorld::Impl& world = m_impl->world;

		character.SetPosition(ToJoltVector(position));
		// 落ちていた速さを残すと、置いた先ですぐに速く落ちるため。
		character.SetLinearVelocity(JPH::Vec3::sZero());
		// 置いた先で接地を取り直す。
		const QueryFilter filter(world.physicsSystem, m_impl->layer);
		character.RefreshContacts(filter.broadPhaseLayerFilter, filter.objectLayerFilter, filter.bodyFilter, JPH::ShapeFilter{}, world.temporaryAllocator);
		m_position = position;
	}


	bool CharacterMover::IsOnGround() const
	{
		return physics::IsOnGround(*m_impl->character);
	}


	std::optional<HitResult> CharacterMover::FindGround() const
	{
		const float radius = m_impl->radius;
		// 坂では足元より下に地面があるため、下の半球の中心から足元のさらに半径ぶん下まで調べる。
		const JPH::Vec3 start = ToJoltVector(m_position) + JPH::Vec3(0.0f, radius, 0.0f);
		const JPH::Vec3 movement(0.0f, -radius * 2.0f, 0.0f);
		const QueryFilter filter(m_impl->world.physicsSystem, m_impl->layer, GetBody());
		return RaycastNearest(m_impl->world.physicsSystem, start, movement, filter);
	}


	BodyId CharacterMover::GetBody() const
	{
		return BodyId{ m_impl->character->GetInnerBodyID().GetIndexAndSequenceNumber() };
	}
} // namespace fangEngine::physics
