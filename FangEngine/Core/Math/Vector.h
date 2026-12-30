/**
 * @file Vector.h
 * @brief 2次元から4次元のベクトルの型と、ベクトルどうしの計算をまとめたファイル
 * 座標は左手系で、右が+X、上が+Y、前が+Z
 */
#pragma once
#include <DirectXMath.h>
#include <cmath>

#include "Core/Math/Math.h"


namespace fangEngine::core
{
	/**
	 * @brief 2次元のベクトル
	 */
	struct Vector2
	{
		float x = 0.0f; // X成分
		float y = 0.0f; // Y成分

		static const Vector2 ZERO; // すべて0
		static const Vector2 ONE;  // すべて1
	};

	inline constexpr Vector2 Vector2::ZERO{ 0.0f, 0.0f };
	inline constexpr Vector2 Vector2::ONE{ 1.0f, 1.0f };


	// Vector2の計算
	constexpr Vector2 operator-(const Vector2& vector) { return Vector2{ -vector.x, -vector.y }; }
	constexpr Vector2 operator+(const Vector2& a, const Vector2& b) { return Vector2{ a.x + b.x, a.y + b.y }; }
	constexpr Vector2 operator-(const Vector2& a, const Vector2& b) { return Vector2{ a.x - b.x, a.y - b.y }; }
	constexpr Vector2 operator*(const Vector2& vector, float scale) { return Vector2{ vector.x * scale, vector.y * scale }; }
	constexpr Vector2 operator*(float scale, const Vector2& vector) { return vector * scale; }
	constexpr Vector2 operator/(const Vector2& vector, float scale) { return Vector2{ vector.x / scale, vector.y / scale }; }
	constexpr Vector2& operator+=(Vector2& a, const Vector2& b) { return a = a + b; }
	constexpr Vector2& operator-=(Vector2& a, const Vector2& b) { return a = a - b; }
	constexpr Vector2& operator*=(Vector2& vector, float scale) { return vector = vector * scale; }
	constexpr Vector2& operator/=(Vector2& vector, float scale) { return vector = vector / scale; }

	/** @brief 内積 */
	constexpr float Dot(const Vector2& a, const Vector2& b) { return a.x * b.x + a.y * b.y; }

	/** @brief 長さの2乗 */
	constexpr float LengthSquared(const Vector2& vector) { return Dot(vector, vector); }

	/** @brief 長さ */
	inline float Length(const Vector2& vector) { return std::sqrt(LengthSquared(vector)); }

	/** @brief 長さを1にする */
	inline Vector2 Normalize(const Vector2& vector)
	{
		const float length = Length(vector);
		if (length < NEARLY_EQUAL_TOLERANCE) return Vector2::ZERO;
		return vector / length;
	}

	/** @brief 2点の間の距離 */
	inline float Distance(const Vector2& a, const Vector2& b) { return Length(b - a); }

	/** @brief 2つのベクトルの間を割合で取る */
	constexpr Vector2 Lerp(const Vector2& start, const Vector2& end, float rate) { return start + (end - start) * rate; }




	/*************************************************************/


	/**
	 * @brief 3次元のベクトル
	 */
	struct Vector3
	{
		float x = 0.0f; // X成分
		float y = 0.0f; // Y成分
		float z = 0.0f; // Z成分

		static const Vector3 ZERO;    // すべて0
		static const Vector3 ONE;     // すべて1
		static const Vector3 RIGHT;   // 右(+X)
		static const Vector3 UP;      // 上(+Y)
		static const Vector3 FORWARD; // 前(+Z)
	};

	inline constexpr Vector3 Vector3::ZERO{ 0.0f, 0.0f, 0.0f };
	inline constexpr Vector3 Vector3::ONE{ 1.0f, 1.0f, 1.0f };
	inline constexpr Vector3 Vector3::RIGHT{ 1.0f, 0.0f, 0.0f };
	inline constexpr Vector3 Vector3::UP{ 0.0f, 1.0f, 0.0f };
	inline constexpr Vector3 Vector3::FORWARD{ 0.0f, 0.0f, 1.0f };


	// Vector3の計算
	constexpr Vector3 operator-(const Vector3& vector) { return Vector3{ -vector.x, -vector.y, -vector.z }; }
	constexpr Vector3 operator+(const Vector3& a, const Vector3& b) { return Vector3{ a.x + b.x, a.y + b.y, a.z + b.z }; }
	constexpr Vector3 operator-(const Vector3& a, const Vector3& b) { return Vector3{ a.x - b.x, a.y - b.y, a.z - b.z }; }
	constexpr Vector3 operator*(const Vector3& vector, float scale) { return Vector3{ vector.x * scale, vector.y * scale, vector.z * scale }; }
	constexpr Vector3 operator*(float scale, const Vector3& vector) { return vector * scale; }
	constexpr Vector3 operator/(const Vector3& vector, float scale) { return Vector3{ vector.x / scale, vector.y / scale, vector.z / scale }; }
	constexpr Vector3& operator+=(Vector3& a, const Vector3& b) { return a = a + b; }
	constexpr Vector3& operator-=(Vector3& a, const Vector3& b) { return a = a - b; }
	constexpr Vector3& operator*=(Vector3& vector, float scale) { return vector = vector * scale; }
	constexpr Vector3& operator/=(Vector3& vector, float scale) { return vector = vector / scale; }

	/** @brief 内積 */
	constexpr float Dot(const Vector3& a, const Vector3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

	/** @brief 外積 */
	constexpr Vector3 Cross(const Vector3& a, const Vector3& b) { return Vector3{ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }

	/** @brief 長さの2乗 */
	constexpr float LengthSquared(const Vector3& vector) { return Dot(vector, vector); }

	/** @brief 長さ */
	inline float Length(const Vector3& vector) { return std::sqrt(LengthSquared(vector)); }

	/** @brief 長さを1にする */
	inline Vector3 Normalize(const Vector3& vector)
	{
		const float length = Length(vector);
		if (length < NEARLY_EQUAL_TOLERANCE) return Vector3::ZERO;
		return vector / length;
	}

	/** @brief 2点の間の距離 */
	inline float Distance(const Vector3& a, const Vector3& b) { return Length(b - a); }

	/** @brief 2つのベクトルの間を割合で取る */
	constexpr Vector3 Lerp(const Vector3& start, const Vector3& end, float rate) { return start + (end - start) * rate; }

	/**
	 * @brief 速さを持ったまま目標へ滑らかに近づける
	 * 軸ごとに呼ぶと斜めに追う道筋が曲がるため、3軸まとめて計算する
	 */
	inline Vector3 SmoothDamp(const Vector3& current, const Vector3& target, Vector3& velocity, float smoothTime, float deltaTime)
	{
		// 0で割らないため
		if (smoothTime < 1.0e-4f) smoothTime = 1.0e-4f;

		// ばねの減衰をexpの近似で解く
		const float   omega   = 2.0f / smoothTime;
		const float   x       = omega * deltaTime;
		const float   decay   = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
		const Vector3 change  = current - target;
		const Vector3 impulse = (velocity + change * omega) * deltaTime;
		velocity              = (velocity - impulse * omega) * decay;
		Vector3 result        = target + (change + impulse) * decay;

		// 目標を通り越したら、目標で止める
		if (Dot(target - current, result - target) > 0.0f) {
			result   = target;
			velocity = Vector3::ZERO;
		}
		return result;
	}

	/** @brief 長さを上限までに縮める */
	inline Vector3 ClampLength(const Vector3& vector, float maxLength)
	{
		const float lengthSquared = LengthSquared(vector);
		if (lengthSquared <= maxLength * maxLength) return vector;
		return vector * (maxLength / std::sqrt(lengthSquared));
	}

	/** @brief 平面に落とす */
	constexpr Vector3 ProjectOnPlane(const Vector3& vector, const Vector3& planeNormal)
	{
		const float normalLengthSquared = LengthSquared(planeNormal);
		if (normalLengthSquared < NEARLY_EQUAL_TOLERANCE * NEARLY_EQUAL_TOLERANCE) return vector;
		return vector - planeNormal * (Dot(vector, planeNormal) / normalLengthSquared);
	}

	/** @brief 2つのベクトルの間の角度 */
	inline float Angle(const Vector3& from, const Vector3& to)
	{
		const float lengthProduct = std::sqrt(LengthSquared(from) * LengthSquared(to));
		if (lengthProduct < NEARLY_EQUAL_TOLERANCE) return 0.0f;
		return std::acos(Clamp(Dot(from, to) / lengthProduct, -1.0f, 1.0f));
	}

	/** @brief 軸の周りで、fromからtoへ回る向き付きの角度 */
	inline float SignedAngle(const Vector3& from, const Vector3& to, const Vector3& axis)
	{
		const float angle = Angle(from, to);
		return Dot(axis, Cross(from, to)) < 0.0f ? -angle : angle;
	}

	/** @brief DirectXMathの形に変える */
	inline DirectX::XMVECTOR ToXMVECTOR(const Vector3& vector) { return DirectX::XMVectorSet(vector.x, vector.y, vector.z, 0.0f); }

	/** @brief DirectXMathの形から戻す */
	inline Vector3 ToVector3(DirectX::FXMVECTOR vector)
	{
		DirectX::XMFLOAT3 result{};
		DirectX::XMStoreFloat3(&result, vector);
		return Vector3{ result.x, result.y, result.z };
	}




	/*************************************************************/


	/**
	 * @brief 4次元のベクトル
	 */
	struct Vector4
	{
		float x = 0.0f; // X成分
		float y = 0.0f; // Y成分
		float z = 0.0f; // Z成分
		float w = 0.0f; // W成分

		static const Vector4 ZERO; // すべて0
		static const Vector4 ONE;  // すべて1
	};

	inline constexpr Vector4 Vector4::ZERO{ 0.0f, 0.0f, 0.0f, 0.0f };
	inline constexpr Vector4 Vector4::ONE{ 1.0f, 1.0f, 1.0f, 1.0f };


	// Vector4の計算
	constexpr Vector4 operator-(const Vector4& vector) { return Vector4{ -vector.x, -vector.y, -vector.z, -vector.w }; }
	constexpr Vector4 operator+(const Vector4& a, const Vector4& b) { return Vector4{ a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w }; }
	constexpr Vector4 operator-(const Vector4& a, const Vector4& b) { return Vector4{ a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w }; }
	constexpr Vector4 operator*(const Vector4& vector, float scale) { return Vector4{ vector.x * scale, vector.y * scale, vector.z * scale, vector.w * scale }; }
	constexpr Vector4 operator*(float scale, const Vector4& vector) { return vector * scale; }
	constexpr Vector4 operator/(const Vector4& vector, float scale) { return Vector4{ vector.x / scale, vector.y / scale, vector.z / scale, vector.w / scale }; }
	constexpr Vector4& operator+=(Vector4& a, const Vector4& b) { return a = a + b; }
	constexpr Vector4& operator-=(Vector4& a, const Vector4& b) { return a = a - b; }
	constexpr Vector4& operator*=(Vector4& vector, float scale) { return vector = vector * scale; }
	constexpr Vector4& operator/=(Vector4& vector, float scale) { return vector = vector / scale; }

	/** @brief 内積 */
	constexpr float Dot(const Vector4& a, const Vector4& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }

	/** @brief 長さの2乗 */
	constexpr float LengthSquared(const Vector4& vector) { return Dot(vector, vector); }

	/** @brief 長さ */
	inline float Length(const Vector4& vector) { return std::sqrt(LengthSquared(vector)); }

	/** @brief 長さを1にする */
	inline Vector4 Normalize(const Vector4& vector)
	{
		const float length = Length(vector);
		if (length < NEARLY_EQUAL_TOLERANCE) return Vector4::ZERO;
		return vector / length;
	}

	/** @brief 2点の間の距離 */
	inline float Distance(const Vector4& a, const Vector4& b) { return Length(b - a); }

	/** @brief 2つのベクトルの間を割合で取る */
	constexpr Vector4 Lerp(const Vector4& start, const Vector4& end, float rate) { return start + (end - start) * rate; }
} // namespace fangEngine::core
