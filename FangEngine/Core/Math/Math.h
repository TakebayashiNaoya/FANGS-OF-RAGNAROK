/**
 * @file Math.h
 * @brief 数1つを扱う計算の関数をまとめたファイル
 * 角度はすべてラジアン
 */
#pragma once
#include <cmath>


namespace fangEngine::core
{
	constexpr float PI                     = 3.14159265358979323846f; // 円周率
	constexpr float NEARLY_EQUAL_TOLERANCE = 1.0e-5f;                 // floatを等しいとみなす差の既定値

	/** @brief 度をラジアンに変える */
	constexpr float DegreesToRadians(float degrees) { return degrees * (PI / 180.0f); }

	/** @brief ラジアンを度に変える */
	constexpr float RadiansToDegrees(float radians) { return radians * (180.0f / PI); }

	/** @brief 範囲の中に収める */
	constexpr float Clamp(float value, float minimum, float maximum)
	{
		if (value < minimum) return minimum;
		if (value > maximum) return maximum;
		return value;
	}

	/** @brief 0から1に収める */
	constexpr float Saturate(float value) { return Clamp(value, 0.0f, 1.0f); }

	/** @brief 2つの値の間を割合で取る */
	constexpr float Lerp(float start, float end, float rate) { return start + (end - start) * rate; }

	/** @brief 値が2つの値の間のどの割合にあるか */
	constexpr float InverseLerp(float start, float end, float value)
	{
		if (start == end) return 0.0f;
		return (value - start) / (end - start);
	}

	/** @brief 範囲を別の範囲に移し替える */
	constexpr float Remap(float value, float inputStart, float inputEnd, float outputStart, float outputEnd)
	{
		return Lerp(outputStart, outputEnd, Saturate(InverseLerp(inputStart, inputEnd, value)));
	}

	/** @brief 始まりと終わりが緩やかな曲線で0から1に変える */
	constexpr float SmoothStep(float start, float end, float value)
	{
		const float rate = Saturate(InverseLerp(start, end, value));
		return rate * rate * (3.0f - 2.0f * rate);
	}

	/** @brief 目標へ決まった量だけ近づける */
	constexpr float MoveTowards(float current, float target, float maxDelta)
	{
		const float delta = target - current;
		if (delta <= maxDelta && delta >= -maxDelta) return target;
		return current + (delta > 0.0f ? maxDelta : -maxDelta);
	}

	/** @brief フレームレートに左右されずに目標へ滑らかに近づける */
	inline float Damp(float current, float target, float speed, float deltaTime)
	{
		return Lerp(current, target, 1.0f - std::exp(-speed * deltaTime));
	}

	/** @brief 速さを持ったまま目標へ滑らかに近づける */
	inline float SmoothDamp(float current, float target, float& velocity, float smoothTime, float deltaTime)
	{
		// 0で割らないため
		if (smoothTime < 1.0e-4f) smoothTime = 1.0e-4f;

		// ばねの減衰をexpの近似で解く
		const float omega   = 2.0f / smoothTime;
		const float x       = omega * deltaTime;
		const float decay   = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
		const float change  = current - target;
		const float impulse = (velocity + omega * change) * deltaTime;
		velocity            = (velocity - omega * impulse) * decay;
		float result        = target + (change + impulse) * decay;

		// 目標を通り越したら、目標で止める
		if ((target - current > 0.0f) == (result > target)) {
			result   = target;
			velocity = 0.0f;
		}
		return result;
	}

	/** @brief -πからπに収める */
	inline float WrapAngle(float radians) { return std::remainder(radians, 2.0f * PI); }

	/** @brief 近いほうの回り方で、目標まで何ラジアンあるか */
	inline float DeltaAngle(float current, float target) { return WrapAngle(target - current); }

	/** @brief 近いほうの回り方で、目標の角度へ決まった量だけ近づける */
	inline float MoveTowardsAngle(float current, float target, float maxDelta)
	{
		return WrapAngle(current + Clamp(DeltaAngle(current, target), -maxDelta, maxDelta));
	}

	/** @brief 誤差を許して比べる */
	inline bool NearlyEqual(float a, float b, float tolerance = NEARLY_EQUAL_TOLERANCE)
	{
		return std::fabs(a - b) <= tolerance;
	}
} // namespace fangEngine::core
