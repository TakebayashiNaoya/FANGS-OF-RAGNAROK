/**
 * @file PhysicsWorld.cpp
 * @brief PhysicsWorldの実装。
 */
#include "PhysicsWorld.h"

#include <cstdarg>
#include <cstdio>
#include <iterator>

#include "Core/Log.h"

#include "Physics/Jolt/PhysicsWorldImpl.h"
#include "Physics/Jolt/JoltMemory.h"
#include "Physics/Jolt/JoltShape.h"
#include "Physics/Jolt/JoltQuery.h"
#include "Physics/Collider.h"

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/IssueReporting.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/RegisterTypes.h>


namespace fangEngine::physics
{
	namespace
	{
		constexpr float FIXED_STEP_SECONDS   = 1.0f / 60.0f;
		constexpr int   MAX_STEPS_PER_FRAME  = 2;

		// Joltの型の登録はプロセスに1つしかないため、PhysicsWorldの数を数えて最初と最後だけ行う。
		int g_worldCount = 0;


		void LogJoltError(const char* text)
		{
			wchar_t wideText[1024]{};
			MultiByteToWideChar(CP_UTF8, 0, text, -1, wideText, static_cast<int>(std::size(wideText)) - 1);
			core::LogError(wideText);
		}


		void TraceToLog(const char* format, ...)
		{
			char text[1024]{};
			va_list arguments;
			va_start(arguments, format);
			std::vsnprintf(text, sizeof(text), format, arguments);
			va_end(arguments);
			LogJoltError(text);
		}


#ifdef JPH_ENABLE_ASSERTS
		bool AssertFailedToLog(const char* expression, const char* message, const char* file, JPH::uint line)
		{
			char text[1024]{};
			std::snprintf(text, sizeof(text), "%s:%u: (%s) %s", file, line, expression, message != nullptr ? message : "");
			LogJoltError(text);
			// デバッガーがないと止めても誰も気づかないため、あるときだけ止める。
			return IsDebuggerPresent() != FALSE;
		}
#endif


		// 書き間違いはログに出してnullptrを返す。
		JPH::RefConst<JPH::Shape> CreateCheckedSphereShape(float radius)
		{
			if (radius <= 0.0f) {
				core::LogError(L"球の半径は0より大きくしてください。");
				return nullptr;
			}

			const JPH::RefConst<JPH::Shape> shape = CreateSphereShape(radius);
			if (shape == nullptr) core::LogError(L"球の形を作れませんでした。");
			return shape;
		}
	} // namespace


	std::unique_ptr<Collider> PhysicsWorld::Impl::AddStaticBody(const JPH::Shape* shape, std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, bool isSensor)
	{
		JPH::BodyCreationSettings settings(
			shape,
			ToJoltVector(position),
			ToJoltQuaternion(rotation),
			JPH::EMotionType::Static,
			layer
		);
		settings.mIsSensor = isSensor;

		const JPH::BodyID body = physicsSystem.GetBodyInterface().CreateAndAddBody(settings, JPH::EActivation::DontActivate);
		if (body.IsInvalid()) {
			core::LogError(L"ボディの数が上限に達したため、作れませんでした。");
			return nullptr;
		}
		return std::unique_ptr<Collider>(new (memory, core::enMemoryCategory_Physics, "Collider") Collider(*this, BodyId{ body.GetIndexAndSequenceNumber() }));
	}


	PhysicsWorld::PhysicsWorld(core::Memory& memory)
	{
		// 2つ目の世界が別のmemoryを渡したら止めるため、毎回呼ぶ。
		RegisterJoltAllocator(memory);

		if (g_worldCount == 0) {
			// RegisterTypesは定義の食い違いをTraceで知らせてから止まるため、先に差し替える。
			JPH::Trace = TraceToLog;
			JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = AssertFailedToLog;)

			JPH::Factory::sInstance = new JPH::Factory();
			JPH::RegisterTypes();
		}
		++g_worldCount;

		m_impl = std::make_unique<Impl>(memory);
		m_impl->physicsSystem.Init(
			Impl::MAX_BODIES,
			0, // ボディのミューテックスの数。0はJoltが決める。
			Impl::MAX_BODY_PAIRS,
			Impl::MAX_CONTACT_CONSTRAINTS,
			m_impl->broadPhaseLayerInterface,
			m_impl->objectVsBroadPhaseLayerFilter,
			m_impl->objectLayerPairFilter
		);
	}


	PhysicsWorld::~PhysicsWorld()
	{
		// 型の登録を消す前に、PhysicsWorldの中身を片付ける。
		m_impl.reset();

		--g_worldCount;
		if (g_worldCount == 0) {
			JPH::UnregisterTypes();
			delete JPH::Factory::sInstance;
			JPH::Factory::sInstance = nullptr;
			UnregisterJoltAllocator();
		}
	}


	void PhysicsWorld::SetLayersCollide(std::uint8_t layerA, std::uint8_t layerB, bool collide)
	{
		if (IsValidLayer(layerA) == false || IsValidLayer(layerB) == false) return;

		if (collide) {
			m_impl->objectLayerPairFilter.EnableCollision(layerA, layerB);
		}
		else {
			m_impl->objectLayerPairFilter.DisableCollision(layerA, layerB);
		}
	}


	bool PhysicsWorld::GetLayersCollide(std::uint8_t layerA, std::uint8_t layerB) const
	{
		if (IsValidLayer(layerA) == false || IsValidLayer(layerB) == false) return false;

		return m_impl->objectLayerPairFilter.ShouldCollide(layerA, layerB);
	}


	std::unique_ptr<Collider> PhysicsWorld::CreateStaticBox(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, const core::Vector3& size)
	{
		if (IsValidLayer(layer) == false) return nullptr;
		if (size.x <= 0.0f || size.y <= 0.0f || size.z <= 0.0f) {
			core::LogError(L"箱の大きさは0より大きくしてください。");
			return nullptr;
		}

		const JPH::RefConst<JPH::Shape> shape = CreateBoxShape(size);
		if (shape == nullptr) {
			core::LogError(L"箱の形を作れませんでした。");
			return nullptr;
		}
		return m_impl->AddStaticBody(shape, layer, position, rotation);
	}


	std::unique_ptr<Collider> PhysicsWorld::CreateStaticSphere(std::uint8_t layer, const core::Vector3& position, float radius)
	{
		if (IsValidLayer(layer) == false) return nullptr;
		const JPH::RefConst<JPH::Shape> shape = CreateCheckedSphereShape(radius);
		if (shape == nullptr) return nullptr;
		return m_impl->AddStaticBody(shape, layer, position, core::Quaternion::IDENTITY);
	}


	std::unique_ptr<Collider> PhysicsWorld::CreateStaticSensorSphere(std::uint8_t layer, const core::Vector3& position, float radius)
	{
		if (IsValidLayer(layer) == false) return nullptr;
		const JPH::RefConst<JPH::Shape> shape = CreateCheckedSphereShape(radius);
		if (shape == nullptr) return nullptr;
		return m_impl->AddStaticBody(shape, layer, position, core::Quaternion::IDENTITY, true);
	}


	std::unique_ptr<Collider> PhysicsWorld::CreateStaticCapsule(std::uint8_t layer, const core::Vector3& pointA, const core::Vector3& pointB, float radius)
	{
		if (IsValidLayer(layer) == false) return nullptr;
		if (radius <= 0.0f) {
			core::LogError(L"カプセルの半径は0より大きくしてください。");
			return nullptr;
		}
		if (core::Distance(pointA, pointB) < core::NEARLY_EQUAL_TOLERANCE) {
			core::LogError(L"カプセルの両端の点は離してください。");
			return nullptr;
		}

		const JPH::RefConst<JPH::Shape> shape = CreateCapsuleShape(radius, pointA, pointB);
		if (shape == nullptr) {
			core::LogError(L"カプセルの形を作れませんでした。");
			return nullptr;
		}
		const JPH::RMat44 transform = GetCapsuleTransform(pointA, pointB);
		return m_impl->AddStaticBody(shape, layer, ToVector3(transform.GetTranslation()), ToQuaternion(transform.GetQuaternion()));
	}


	std::unique_ptr<Collider> PhysicsWorld::CreateStaticCapsule(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, float radius, float height)
	{
		if (height <= radius * 2.0f) {
			core::LogError(L"カプセルの全高は半径の2倍より大きくしてください。");
			return nullptr;
		}

		// 両端の半球の中心は、中心から全高の半分より半径だけ内側にある。
		const core::Vector3 halfAxis = core::Rotate(rotation, core::Vector3{ 0.0f, height * 0.5f - radius, 0.0f });
		return CreateStaticCapsule(layer, position - halfAxis, position + halfAxis, radius);
	}


	std::unique_ptr<Collider> PhysicsWorld::CreateStaticMesh(std::uint8_t layer, const core::Vector3& position, const core::Quaternion& rotation, std::span<const core::Vector3> vertices, std::span<const std::uint32_t> indices)
	{
		if (IsValidLayer(layer) == false) return nullptr;

		if (vertices.empty()) {
			core::LogError(L"メッシュの頂点が空です。");
			return nullptr;
		}

		if (indices.size() % 3 != 0) {
			core::LogError(L"メッシュの添字の数は3の倍数にしてください。");
			return nullptr;
		}

		// Joltは作る前に添字で頂点を読み、範囲外でも確かめないため、ここで断る。
		for (const std::uint32_t index : indices) {
			if (index >= vertices.size()) {
				core::LogError(L"メッシュの添字が頂点の数を超えています。");
				return nullptr;
			}
		}

		const JPH::RefConst<JPH::Shape> shape = CreateMeshShape(vertices, indices);
		if (shape == nullptr) {
			core::LogError(L"メッシュの形を作れませんでした。");
			return nullptr;
		}
		return m_impl->AddStaticBody(shape, layer, position, rotation);
	}


	bool PhysicsWorld::IsValid(BodyId body) const
	{
		if (body.value == BodyId::INVALID_VALUE) return false;

		return m_impl->physicsSystem.GetBodyInterface().IsAdded(ToJoltBodyId(body));
	}


	std::optional<HitResult> PhysicsWorld::RaycastDistance(const core::Vector3& start, const core::Vector3& direction, float maxDistance, std::uint8_t layer, BodyId ignoredBody) const
	{
		if (IsValidLayer(layer) == false) return std::nullopt;

		const std::optional<JPH::Vec3> movement = ToMovement(direction, maxDistance);
		if (movement.has_value() == false) return std::nullopt;

		const QueryFilter filter(m_impl->physicsSystem, layer, ignoredBody);
		return RaycastNearest(m_impl->physicsSystem, ToJoltVector(start), *movement, filter);
	}


	std::optional<HitResult> PhysicsWorld::RaycastInfinite(const core::Vector3& start, const core::Vector3& direction, std::uint8_t layer, BodyId ignoredBody) const
	{
		return RaycastDistance(start, direction, INFINITE_QUERY_DISTANCE, layer, ignoredBody);
	}


	std::optional<HitResult> PhysicsWorld::RaycastBetween(const core::Vector3& start, const core::Vector3& end, std::uint8_t layer, BodyId ignoredBody) const
	{
		const core::Vector3 offset = end - start;
		return RaycastDistance(start, offset, core::Length(offset), layer, ignoredBody);
	}


	int PhysicsWorld::StepFixed(float deltaTime)
	{
		m_accumulator += deltaTime;

		int stepCount = 0;
		while (m_accumulator >= FIXED_STEP_SECONDS && stepCount < MAX_STEPS_PER_FRAME) {
			m_impl->physicsSystem.Update(FIXED_STEP_SECONDS, 1, &m_impl->temporaryAllocator, &m_impl->jobSystem);
			m_accumulator -= FIXED_STEP_SECONDS;
			++stepCount;
		}

		// 持ち越すと次のフレームも上限まで進み、重いフレームが続いてしまうため、上限で進めきれなかったぶんは捨てる。
		if (m_accumulator >= FIXED_STEP_SECONDS) {
			m_accumulator = 0.0f;
		}
		return stepCount;
	}
} // namespace fangEngine::physics
