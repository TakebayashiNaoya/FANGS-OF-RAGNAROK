/**
 * @file PhysicsDebugDraw.cpp
 * @brief 当たり判定の形を線にする処理。
 * テストのexeが描画とD3D12までリンクしないよう、PhysicsWorld.cppと分けてある。
 */
#include "PhysicsWorld.h"
#include "Physics/Jolt/PhysicsWorldImpl.h"
#include "Render/Debug/DebugLineRenderer.h"


namespace fangEngine::physics
{
#ifdef FANG_DEBUG_OR_PROFILE

	namespace
	{
		/**
		 * @brief Joltが形から作った線を、DebugLineRendererへ流すクラス。
		 * 三角形を線3本に直す所はDebugRendererSimpleが持つ。
		 */
		class LineForwarder final : public JPH::DebugRendererSimple
		{
		public:
			void SetLines(render::DebugLineRenderer* lines) { m_lines = lines; }

			void DrawLine(JPH::RVec3Arg from, JPH::RVec3Arg to, JPH::ColorArg color) override final
			{
				const JPH::Vec4 rgba = color.ToVec4();
				m_lines->AddLine(ToVector3(from), ToVector3(to), core::Vector3(rgba.GetX(), rgba.GetY(), rgba.GetZ()));
			}

			// DebugRenderer.hで純粋仮想関数のため置く。
			// 形の線しか描かせないので呼ばれない。
			void DrawText3D(JPH::RVec3Arg, const std::string_view&, JPH::ColorArg, float) override final {}


		private:
			render::DebugLineRenderer* m_lines = nullptr;
		};
	} // namespace


	void PhysicsWorld::DrawDebug(render::DebugLineRenderer& lines, const core::Vector3& cameraPosition) const
	{
		// JoltのDebugRendererは同時に1つしか作れないため、線を描くPhysicsWorldだけが作る。
		if (m_impl->debugRenderer == nullptr) {
			m_impl->debugRenderer = std::make_unique<LineForwarder>();
		}
		LineForwarder& forwarder = static_cast<LineForwarder&>(*m_impl->debugRenderer);

		// カメラの位置を渡すと、遠い形ほど粗い線になる。
		forwarder.SetCameraPos(ToJoltVector(cameraPosition));
		forwarder.SetLines(&lines);

		JPH::BodyManager::DrawSettings settings;
		settings.mDrawShapeWireframe = true;
		m_impl->physicsSystem.DrawBodies(settings, &forwarder);

		forwarder.SetLines(nullptr);
	}

#else

	void PhysicsWorld::DrawDebug(render::DebugLineRenderer&, const core::Vector3&) const {}

#endif // FANG_DEBUG_OR_PROFILE
} // namespace fangEngine::physics
