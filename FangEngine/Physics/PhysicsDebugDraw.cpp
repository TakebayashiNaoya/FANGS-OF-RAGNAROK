/**
 * @file PhysicsDebugDraw.cpp
 * @brief 当たりの形を線にする処理
 * @details テストのexeが描画とD3D12までリンクしないよう、PhysicsWorld.cppと分けてある。
 */
#include "PhysicsWorld.h"
#include <cmath>
#include "Core/Math/Math.h"
#include "Physics/Shape/WorldShape.h"
#include "Render/DebugLineRenderer.h"


namespace fangEngine::physics
{
#ifdef FANG_DEBUG_OR_PROFILE

	namespace
	{
		constexpr int CIRCLE_SEGMENT_COUNT = 24;

		const core::Vector3 ENABLED_COLOR{ 0.2f, 1.0f, 0.2f };
		const core::Vector3 DISABLED_COLOR{ 0.5f, 0.5f, 0.5f };

		/**
		 * @brief centerを中心に、axisUからaxisVへ回る向きで弧を描く
		 * @param axisU 長さ1で、axisVと直交する
		 */
		void DrawArc(render::DebugLineRenderer& lines, const core::Vector3& center, const core::Vector3& axisU, const core::Vector3& axisV, float radius, float startRadians, float endRadians, const core::Vector3& color)
		{
			const int segmentCount = static_cast<int>(std::ceil(CIRCLE_SEGMENT_COUNT * (endRadians - startRadians) / (2.0f * core::PI)));
			const float stepRadians = (endRadians - startRadians) / segmentCount;

			core::Vector3 previous = center + (axisU * std::cos(startRadians) + axisV * std::sin(startRadians)) * radius;
			for (int segment = 1; segment <= segmentCount; ++segment)
			{
				const float radians = startRadians + stepRadians * segment;
				const core::Vector3 current = center + (axisU * std::cos(radians) + axisV * std::sin(radians)) * radius;
				lines.AddLine(previous, current, color);
				previous = current;
			}
		}

		void DrawCircle(render::DebugLineRenderer& lines, const core::Vector3& center, const core::Vector3& axisU, const core::Vector3& axisV, float radius, const core::Vector3& color)
		{
			DrawArc(lines, center, axisU, axisV, radius, 0.0f, 2.0f * core::PI, color);
		}

		void DrawSphere(render::DebugLineRenderer& lines, const WorldSphere& sphere, const core::Vector3& color)
		{
			DrawCircle(lines, sphere.center, core::Vector3::RIGHT, core::Vector3::UP, sphere.radius, color);
			DrawCircle(lines, sphere.center, core::Vector3::UP, core::Vector3::FORWARD, sphere.radius, color);
			DrawCircle(lines, sphere.center, core::Vector3::FORWARD, core::Vector3::RIGHT, sphere.radius, color);
		}

		void DrawCapsule(render::DebugLineRenderer& lines, const WorldCapsule& capsule, const core::Vector3& color)
		{
			// 芯の長さが0なら球と同じなので、軸は何でもよい
			const core::Vector3 segment = capsule.pointB - capsule.pointA;
			const core::Vector3 axis = core::LengthSquared(segment) > 0.0f ? core::Normalize(segment) : core::Vector3::UP;

			// 軸と直交する2本を作る。軸とほぼ平行な向きと外積を取ると長さが0に近づくため、そのときは別の向きを使う
			const core::Vector3 reference = std::abs(axis.y) < 0.99f ? core::Vector3::UP : core::Vector3::RIGHT;
			const core::Vector3 axisU = core::Normalize(core::Cross(axis, reference));
			const core::Vector3 axisV = core::Cross(axis, axisU);
			const float radius = capsule.radius;

			// 両端の輪と、それをつなぐ4本
			DrawCircle(lines, capsule.pointA, axisU, axisV, radius, color);
			DrawCircle(lines, capsule.pointB, axisU, axisV, radius, color);
			lines.AddLine(capsule.pointA + axisU * radius, capsule.pointB + axisU * radius, color);
			lines.AddLine(capsule.pointA - axisU * radius, capsule.pointB - axisU * radius, color);
			lines.AddLine(capsule.pointA + axisV * radius, capsule.pointB + axisV * radius, color);
			lines.AddLine(capsule.pointA - axisV * radius, capsule.pointB - axisV * radius, color);

			// 両端の半球は、軸を含む2つの面で半円にする
			DrawArc(lines, capsule.pointB, axisU, axis, radius, 0.0f, core::PI, color);
			DrawArc(lines, capsule.pointB, axisV, axis, radius, 0.0f, core::PI, color);
			DrawArc(lines, capsule.pointA, axisU, -axis, radius, 0.0f, core::PI, color);
			DrawArc(lines, capsule.pointA, axisV, -axis, radius, 0.0f, core::PI, color);
		}

		void DrawBox(render::DebugLineRenderer& lines, const WorldBox& box, const core::Vector3& color)
		{
			const core::Vector3 x = box.axisX * box.halfSize.x;
			const core::Vector3 y = box.axisY * box.halfSize.y;
			const core::Vector3 z = box.axisZ * box.halfSize.z;

			// 番号のビット0がx、1がy、2がzの符号(0なら-、1なら+)
			core::Vector3 corners[8];
			for (int index = 0; index < 8; ++index)
			{
				corners[index] = box.center
					+ ((index & 1) ? x : -x)
					+ ((index & 2) ? y : -y)
					+ ((index & 4) ? z : -z);
			}

			// 1ビットだけ違う角どうしが辺になる
			for (int index = 0; index < 8; ++index)
			{
				for (int bit = 1; bit < 8; bit <<= 1)
				{
					if ((index & bit) == 0) lines.AddLine(corners[index], corners[index | bit], color);
				}
			}
		}

		const core::Vector3& ChooseColor(const ColliderBase& collider)
		{
			return collider.isEnabled ? ENABLED_COLOR : DISABLED_COLOR;
		}
	}


	void PhysicsWorld::DrawDebug(render::DebugLineRenderer& lines) const
	{
		m_spheres.ForEach([&](const SphereCollider& sphere) { DrawSphere(lines, ToWorld(sphere), ChooseColor(sphere)); });
		m_capsules.ForEach([&](const CapsuleCollider& capsule) { DrawCapsule(lines, ToWorld(capsule), ChooseColor(capsule)); });
		m_boxes.ForEach([&](const BoxCollider& box) { DrawBox(lines, ToWorld(box), ChooseColor(box)); });
	}

#else

	void PhysicsWorld::DrawDebug(render::DebugLineRenderer&) const {}

#endif // FANG_DEBUG_OR_PROFILE
} // namespace fangEngine::physics
