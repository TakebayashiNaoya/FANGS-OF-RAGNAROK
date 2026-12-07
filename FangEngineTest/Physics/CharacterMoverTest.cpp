/**
 * @file CharacterMoverTest.cpp
 * @brief カプセルを面に沿って動かすクラスのテスト
 * @details 床の上面はy = 0。カプセルは半径0.5m、全高2m。
 */
#include <algorithm>
#include <array>
#include <cmath>
#include "Core/Math/Math.h"
#include "Core/Math/Quaternion.h"
#include "Physics/CharacterMover.h"
#include "Physics/PhysicsWorld.h"
#include "ScopedPhysicsWorld.h"
#include "TestHelper.h"


namespace fangEngine::test
{
	using namespace fangEngine::physics;

	namespace
	{
		constexpr std::uint8_t LAYER_STAGE  = 0;
		constexpr std::uint8_t LAYER_PLAYER = 1;

		constexpr float RADIUS     = 0.5f;
		constexpr float HEIGHT     = 2.0f;
		constexpr float DELTA_TIME = 1.0f / 60.0f;

		// CharacterMover.cppのSKIN_WIDTHより少し大きく取る
		constexpr float SKIN_TOLERANCE = 0.006f;

		// 接地したときに床から浮いている高さの上限。沈むほうは1e-8mくらいの丸めだけ許す
		constexpr float GROUND_TOLERANCE = 1.0e-3f;


		struct Room
		{
			ScopedPhysicsWorld scopedWorld;
			PhysicsWorld&      world = PhysicsWorld::GetInstance();

			Room()
			{
				REQUIRE(world.Initialize());
				world.SetLayersCollide(LAYER_STAGE, LAYER_PLAYER, true);
			}

			void AddBox(const core::Vector3& center, const core::Vector3& size)
			{
				world.CreateBox(LAYER_STAGE, nullptr, center, core::Quaternion::IDENTITY, size, core::Vector3::ONE);
			}

			// 上面がy = 0、x・zが±halfWidthの床
			void AddFloor(float halfWidth = 10.0f)
			{
				AddBox(core::Vector3{ 0.0f, -0.5f, 0.0f }, core::Vector3{ halfWidth * 2.0f, 1.0f, halfWidth * 2.0f });
			}

			// 内側の面がx = faceXの壁
			void AddWallX(float faceX)
			{
				AddBox(core::Vector3{ faceX + 0.5f, 2.0f, 0.0f }, core::Vector3{ 1.0f, 4.0f, 20.0f });
			}

			// 内側の面がz = faceZの壁
			// x < 0は高さ0の平らな床、x > 0は10度の下り坂。継ぎ目のx = 0が山になる
			void AddRidgeMesh()
			{
				const float drop = 10.0f * std::tan(core::DegreesToRadians(10.0f));
				const std::array<core::Vector3, 6> vertices = {
					core::Vector3{ -10.0f, 0.0f, -5.0f },
					core::Vector3{ 0.0f, 0.0f, -5.0f },
					core::Vector3{ 0.0f, 0.0f, 5.0f },
					core::Vector3{ -10.0f, 0.0f, 5.0f },
					core::Vector3{ 10.0f, -drop, -5.0f },
					core::Vector3{ 10.0f, -drop, 5.0f },
				};
				const std::array<std::uint32_t, 12> indices = { 0, 1, 2, 0, 2, 3, 1, 4, 5, 1, 5, 2 };
				world.CreateMesh(LAYER_STAGE, nullptr, core::Vector3::ZERO, core::Quaternion::IDENTITY, vertices, indices, core::Vector3::ONE);
			}

			void AddWallZ(float faceZ)
			{
				AddBox(core::Vector3{ 0.0f, 2.0f, faceZ + 0.5f }, core::Vector3{ 20.0f, 4.0f, 1.0f });
			}
		};


		void Initialize(CharacterMover& mover, Room& room, const core::Vector3& position)
		{
			REQUIRE(mover.Initialize(room.world, RADIUS, HEIGHT, LAYER_PLAYER, nullptr, position));
		}
	}


	TEST_CASE("CharacterMover: 床に置くと、その場で接地して沈まない")
	{
		Room room;
		room.AddFloor();
		CharacterMover mover;
		Initialize(mover, room, core::Vector3::ZERO);

		for (int i = 0; i < 60; ++i) {
			mover.Move(core::Vector3::ZERO, DELTA_TIME);
			CHECK(mover.IsOnGround());
			CHECK(mover.GetPosition().y >= -DEFAULT_TOLERANCE);
			CHECK(mover.GetPosition().y <= GROUND_TOLERANCE);
		}
		CHECK(mover.GetPosition().x == 0.0f);
		CHECK(mover.GetPosition().z == 0.0f);
	}


	TEST_CASE("CharacterMover: 1m上から落ちると、床で止まって接地する")
	{
		Room room;
		room.AddFloor();
		CharacterMover mover;
		Initialize(mover, room, core::Vector3{ 0.0f, 1.0f, 0.0f });

		mover.Move(core::Vector3::ZERO, DELTA_TIME);
		CHECK_FALSE(mover.IsOnGround());
		CHECK(mover.GetPosition().y < 1.0f);

		// 1m落ちるのに約0.45秒かかる。余裕を見て1秒回す
		for (int i = 0; i < 60; ++i) mover.Move(core::Vector3::ZERO, DELTA_TIME);
		CHECK(mover.IsOnGround());
		CHECK(mover.GetPosition().y >= -DEFAULT_TOLERANCE);
		CHECK(mover.GetPosition().y <= GROUND_TOLERANCE);
	}


	TEST_CASE("CharacterMover: 床の上を続けて歩くと、高さを保ったまま全部進む")
	{
		Room room;
		room.AddFloor();
		CharacterMover mover;
		Initialize(mover, room, core::Vector3::ZERO);

		for (int i = 0; i < 60; ++i) {
			mover.Move(core::Vector3{ 3.0f, 0.0f, 0.0f }, DELTA_TIME);
			CHECK(mover.IsOnGround());
			CHECK(mover.GetPosition().y <= GROUND_TOLERANCE);
		}
		CHECK(mover.GetPosition().x == doctest::Approx(3.0f).epsilon(1e-4));
		CHECK(mover.GetPosition().z == 0.0f);
	}


	TEST_CASE("CharacterMover: 壁へまっすぐ押すと、壁の手前で止まる")
	{
		Room room;
		room.AddFloor();
		room.AddWallX(2.0f);
		CharacterMover mover;
		Initialize(mover, room, core::Vector3::ZERO);

		for (int i = 0; i < 60; ++i) mover.Move(core::Vector3{ 5.0f, 0.0f, 0.0f }, DELTA_TIME);

		// 足元は壁の面から半径ぶん手前。そこからSKIN_WIDTHまで離れてよい
		const float wallLimit = 2.0f - RADIUS;
		CHECK(mover.GetPosition().x <= wallLimit);
		CHECK(mover.GetPosition().x >= wallLimit - SKIN_TOLERANCE);
		CHECK(mover.GetPosition().z == doctest::Approx(0.0f));
		CHECK(mover.IsOnGround());
	}


	TEST_CASE("CharacterMover: 壁へ斜めに押すと、壁に沿って滑る")
	{
		Room room;
		room.AddFloor();
		room.AddWallX(1.0f);
		CharacterMover mover;
		Initialize(mover, room, core::Vector3{ 0.5f - SKIN_TOLERANCE, 0.0f, 0.0f });

		// 壁に当たった後も、zは押した速さのまま進む。壁で削られるのはxだけのため
		for (int i = 0; i < 60; ++i) mover.Move(core::Vector3{ 3.0f, 0.0f, 3.0f }, DELTA_TIME);

		CHECK(mover.GetPosition().x <= 1.0f - RADIUS);
		CHECK(mover.GetPosition().x >= 1.0f - RADIUS - SKIN_TOLERANCE);
		CHECK(mover.GetPosition().z == doctest::Approx(3.0f).epsilon(1e-3));
		CHECK(mover.GetSlideCount() <= 2);
	}


	TEST_CASE("CharacterMover: 角へ押し続けても震えない")
	{
		Room room;
		room.AddFloor();
		room.AddWallX(1.0f);
		room.AddWallZ(1.0f);
		CharacterMover mover;
		Initialize(mover, room, core::Vector3::ZERO);

		core::Vector3 previous = mover.GetPosition();
		for (int i = 0; i < 100; ++i) {
			mover.Move(core::Vector3{ 3.0f, 0.0f, 3.0f }, DELTA_TIME);
			CHECK(mover.GetSlideCount() <= 2);

			// 角へ着くまでの約0.2秒は、進んでいて当たり前なので見ない
			if (i >= 20) CHECK(IsNear(mover.GetPosition(), previous, 1.0e-3f));
			previous = mover.GetPosition();
		}

		const float wallLimit = 1.0f - RADIUS;
		CHECK(mover.GetPosition().x <= wallLimit);
		CHECK(mover.GetPosition().x >= wallLimit - SKIN_TOLERANCE);
		CHECK(mover.GetPosition().z <= wallLimit);
		CHECK(mover.GetPosition().z >= wallLimit - SKIN_TOLERANCE);
	}


	TEST_CASE("CharacterMover: 1回のMoveで2枚の壁に当たると、角で止まる")
	{
		Room room;
		room.AddFloor();
		room.AddWallX(1.0f);
		room.AddWallZ(2.0f);
		CharacterMover mover;
		Initialize(mover, room, core::Vector3::ZERO);

		// 1回でx方向の壁に当たり、滑った先でz方向の壁にも当たる
		mover.Move(core::Vector3{ 3.0f, 0.0f, 3.0f }, 1.0f);

		CHECK(mover.GetSlideCount() >= 2);
		CHECK(mover.GetSlideCount() <= 2);
		CHECK(mover.GetPosition().x <= 1.0f - RADIUS);
		CHECK(mover.GetPosition().x >= 1.0f - RADIUS - SKIN_TOLERANCE);
		CHECK(mover.GetPosition().z <= 2.0f - RADIUS);
		CHECK(mover.GetPosition().z >= 2.0f - RADIUS - SKIN_TOLERANCE);
	}


	TEST_CASE("CharacterMover: 60度の狭い角へ押し続けても、2枚の壁の交線で止まって震えない")
	{
		Room room;
		room.AddFloor();

		// 2枚の壁の面はどちらも(2, y, 0)を通り、x軸から30度ずつ開く
		const core::Vector3 apex{ 2.0f, 2.0f, 0.0f };
		for (const float degrees : { 60.0f, -60.0f }) {
			const core::Quaternion rotation = core::Quaternion::AngleAxis(core::Vector3::UP, core::DegreesToRadians(degrees));
			const core::Vector3 thickness = core::Rotate(rotation, core::Vector3::RIGHT);
			const core::Vector3 inward = thickness.x < 0.0f ? thickness : -thickness; // 壁 ➡ 角の内側
			room.world.CreateBox(LAYER_STAGE, nullptr, apex - inward * 0.5f, rotation, core::Vector3{ 1.0f, 4.0f, 6.0f }, core::Vector3::ONE);
		}

		CharacterMover mover;
		Initialize(mover, room, core::Vector3::ZERO);

		core::Vector3 previous = mover.GetPosition();
		for (int i = 0; i < 100; ++i) {
			mover.Move(core::Vector3{ 3.0f, 0.0f, 0.0f }, DELTA_TIME);
			CHECK(mover.GetSlideCount() <= 2);

			if (i >= 30) CHECK(IsNear(mover.GetPosition(), previous, 1.0e-3f));
			previous = mover.GetPosition();
		}

		// 両方の壁から半径ぶん離れる所はx = 1。壁の法線のxは-0.5なので、SKIN_WIDTHはxで2倍に効く
		CHECK(mover.GetPosition().x <= 1.0f);
		CHECK(mover.GetPosition().x >= 1.0f - SKIN_TOLERANCE * 2.0f);
		CHECK(std::abs(mover.GetPosition().z) <= SKIN_TOLERANCE);
	}


	TEST_CASE("CharacterMover: 坂と壁の角へ斜めに押すと、2枚の交線に沿って登る")
	{
		Room room;
		room.AddFloor();
		room.AddWallZ(1.0f);

		// x = 1から+xへ30度で登る坂
		const float slopeRadians = core::DegreesToRadians(30.0f);
		core::Quaternion rotation = core::Quaternion::AngleAxis(core::Vector3::FORWARD, slopeRadians);
		if (core::Rotate(rotation, core::Vector3::UP).x > 0.0f) rotation = core::Quaternion::AngleAxis(core::Vector3::FORWARD, -slopeRadians);
		const core::Vector3 slopeNormal = core::Rotate(rotation, core::Vector3::UP);
		room.world.CreateBox(LAYER_STAGE, nullptr, core::Vector3{ 1.0f, 0.0f, 0.0f } - slopeNormal * 0.5f, rotation, core::Vector3{ 8.0f, 1.0f, 8.0f }, core::Vector3::ONE);

		CharacterMover mover;
		Initialize(mover, room, core::Vector3{ 0.0f, 0.0f, 1.0f - RADIUS });

		for (int i = 0; i < 60; ++i) mover.Move(core::Vector3{ 3.0f, 0.0f, 3.0f }, DELTA_TIME);

		// 坂の上の足元は、カプセルの丸みのぶん坂の面より少し上にある
		const core::Vector3 position = mover.GetPosition();
		CHECK(position.x > 2.0f);
		CHECK(position.y > (position.x - 1.0f) * std::tan(slopeRadians) - 0.1f);
		CHECK(position.z <= 1.0f - RADIUS);
		CHECK(mover.IsOnGround());
	}


	TEST_CASE("CharacterMover: 壁に接した所から離れると、押した速さのまま進む")
	{
		Room room;
		room.AddFloor();
		room.AddWallX(1.0f);
		CharacterMover mover;
		Initialize(mover, room, core::Vector3{ 1.0f - RADIUS, 0.0f, 0.0f });

		float previousX = mover.GetPosition().x;
		for (int i = 0; i < 10; ++i) {
			mover.Move(core::Vector3{ -3.0f, 0.0f, 0.0f }, DELTA_TIME);
			CHECK(mover.GetPosition().x == doctest::Approx(previousX - 3.0f * DELTA_TIME).epsilon(1e-4));
			CHECK(mover.GetSlideCount() == 1);
			previousX = mover.GetPosition().x;
		}
	}


	TEST_CASE("CharacterMover: 床の端を越えると、接地が外れて落ちる")
	{
		Room room;
		room.AddFloor(1.0f);
		CharacterMover mover;
		Initialize(mover, room, core::Vector3::ZERO);

		// 足元の芯が床の端(x = 1)を越えても、カプセルの丸みが角に載っている間は落ちない。
		// 2秒歩けばx = 6で、床から離れている
		for (int i = 0; i < 120; ++i) mover.Move(core::Vector3{ 3.0f, 0.0f, 0.0f }, DELTA_TIME);

		CHECK_FALSE(mover.IsOnGround());
		CHECK(mover.GetPosition().y < -1.0f);
		CHECK(mover.GetPosition().x > 1.0f + RADIUS);
	}


	TEST_CASE("CharacterMover: メッシュの山の継ぎ目を、水平の速さを落とさずに越える")
	{
		Room room;
		room.AddRidgeMesh();
		CharacterMover mover;
		Initialize(mover, room, core::Vector3{ -2.0f, 0.0f, 0.0f });

		// 秒速3mで2秒。1フレームに0.05m進む
		constexpr float SPEED = 3.0f;
		float smallestStep = SPEED * DELTA_TIME;
		for (int frame = 0; frame < 120; ++frame) {
			const float startX = mover.GetPosition().x;
			mover.Move(core::Vector3{ SPEED, 0.0f, 0.0f }, DELTA_TIME);
			smallestStep = std::min(smallestStep, mover.GetPosition().x - startX);
		}

		CHECK(smallestStep >= SPEED * DELTA_TIME * 0.99f);
		CHECK(mover.GetPosition().x == doctest::Approx(4.0f).epsilon(0.01f));
		CHECK(mover.IsOnGround());
	}
} // namespace fangEngine::test
