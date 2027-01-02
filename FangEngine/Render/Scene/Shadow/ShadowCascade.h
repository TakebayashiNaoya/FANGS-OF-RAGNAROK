/**
 * @file ShadowCascade.h
 * @brief カスケードの分け方と、ライトのビュー射影行列を作る計算
 */
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include "Core/Math/Matrix.h"
#include "Core/Math/Vector.h"

#include "ShadowSettings.h"


namespace fangEngine::render
{
	/**
	 * @brief カスケードの奥の距離を、細かい順に返す
	 * @param logarithmicSplitRatio 0で等間隔、1で対数になり、間は2つを混ぜる。
	 */
	inline std::array<float, MAX_SHADOW_CASCADE_COUNT> CalculateCascadeFarDistances(float nearClip, float shadowDistance, std::uint32_t cascadeCount, float logarithmicSplitRatio)
	{
		std::array<float, MAX_SHADOW_CASCADE_COUNT> farDistances{};
		for (std::uint32_t index = 0; index < cascadeCount; ++index) {
			const float rate = static_cast<float>(index + 1) / static_cast<float>(cascadeCount);
			const float logarithmic = nearClip * std::pow(shadowDistance / nearClip, rate);
			const float uniform = nearClip + (shadowDistance - nearClip) * rate;
			farDistances[index] = logarithmicSplitRatio * logarithmic + (1.0f - logarithmicSplitRatio) * uniform;
		}

		// 計算の誤差で影の距離からずれないよう、最後はちょうどにする。
		farDistances[cascadeCount - 1] = shadowDistance;
		return farDistances;
	}


	/**
	 * @brief カメラの視錐台の1区間を囲む球
	 */
	struct FrustumSphere
	{
		float	centerDistance;	// カメラから、前の向きへ中心までの距離
		float	radius;
	};


	/**
	 * @brief 視錐台の1区間を囲む、一番小さい球を返す
	 * 半径を毎フレーム同じ値にするため、カメラの位置と向きを受け取らない。
	 * 半径が揺れるとテクセルの幅が変わり、スナップしても縁がちらつく。
	 */
	inline FrustumSphere CalculateFrustumSphere(float nearDistance, float farDistance, float verticalFieldOfView, float aspectRatio)
	{
		// 距離1での、中心から隅までの広がりの2乗
		const float tangent = std::tan(verticalFieldOfView * 0.5f);
		const float spreadSquared = (1.0f + aspectRatio * aspectRatio) * tangent * tangent;

		// 奥の面の隅が一番遠いなら、奥の面の中央が中心になる。
		if (spreadSquared >= (farDistance - nearDistance) / (farDistance + nearDistance)) {
			return FrustumSphere{ farDistance, farDistance * std::sqrt(spreadSquared) };
		}

		// そうでなければ、手前と奥の隅から同じ距離の点が中心になる。
		const float centerDistance = (farDistance + nearDistance) * (1.0f + spreadSquared) * 0.5f;
		const float alongDistance = farDistance - centerDistance;
		return FrustumSphere{ centerDistance, std::sqrt(alongDistance * alongDistance + farDistance * farDistance * spreadSquared) };
	}


	/**
	 * @brief カメラの近くで、1枚目だけを使う距離
	 */
	struct NearBlendRange
	{
		float	startDistance;	// ここまでは1枚目だけを使う。
		float	endDistance;	// ここで帯の重みへ移し終える。
	};


	/**
	 * @brief カメラの近くで1枚目だけを使う距離を返す
	 * @param bandWidth 1枚目の帯の幅（m）
	 * @param farDistance 1枚目の区間の奥の距離
	 */
	inline NearBlendRange CalculateNearBlendRange(float bandWidth, float farDistance, float verticalFieldOfView, float aspectRatio)
	{
		// 画面の隅へ向かう視線は帯を斜めに横切るため、中央から隅までの角度のコサインで割る。
		const float tangent = std::tan(verticalFieldOfView * 0.5f);
		const float inverseCosine = std::sqrt(1.0f + (1.0f + aspectRatio * aspectRatio) * tangent * tangent);

		// 区間の奥より先は1枚目に写っていない所があるため、奥までに移し終える。
		const float endDistance = std::min(bandWidth * inverseCosine + bandWidth, farDistance);
		return NearBlendRange{ endDistance - bandWidth, endDistance };
	}


	/**
	 * @brief ワールドの原点に置いた、ライトの向きの回転だけの行列を返す
	 * カメラが動いても格子の向きと位置を変えないため、原点に固定する。
	 */
	inline core::Matrix CalculateLightRotation(const core::Vector3& lightDirection)
	{
		// 太陽がほぼ真上か真下だと、上の向きと重なって行列が作れない。
		const core::Vector3 up = std::abs(lightDirection.y) > 0.99f ? core::Vector3::FORWARD : core::Vector3::UP;
		return core::Matrix::LookAt(core::Vector3::ZERO, lightDirection, up);
	}


	/** @brief ライト空間のxとyを、1テクセルの幅の倍数に丸める */
	inline core::Vector3 SnapToTexel(const core::Vector3& lightSpaceCenter, float texelSize)
	{
		return core::Vector3{
			std::floor(lightSpaceCenter.x / texelSize) * texelSize,
			std::floor(lightSpaceCenter.y / texelSize) * texelSize,
			lightSpaceCenter.z
		};
	}


	/**
	 * @brief 1枚のシャドウマップに写す行列
	 */
	struct LightViewProjection
	{
		core::Matrix	viewProjection;
		float			texelWorldSize;	// 1テクセルがワールドで何mか
	};


	/**
	 * @brief 球を写すライトのビュー射影行列を作る
	 * スナップで中心が半テクセルまで動いても球がはみ出さないため、幅は直径に2テクセルを足す。
	 */
	inline LightViewProjection CalculateLightViewProjection(const core::Vector3& lightDirection, const core::Vector3& sphereCenter, float radius, std::uint32_t shadowMapSize)
	{
		const float diameter = radius * 2.0f;
		const float texelWorldSize = diameter / static_cast<float>(shadowMapSize - 2);
		const float width = diameter + texelWorldSize * 2.0f;

		const core::Matrix rotation = CalculateLightRotation(lightDirection);
		const core::Vector3 lightCenter = SnapToTexel(core::TransformPoint(rotation, sphereCenter), texelWorldSize);

		// 奥行きは球の手前の端を0、奥の端を直径にする。
		const core::Matrix view = rotation * core::Matrix::Translation(core::Vector3{ -lightCenter.x, -lightCenter.y, radius - lightCenter.z });
		const core::Matrix projection = core::Matrix::Orthographic(width, width, 0.0f, diameter);
		return LightViewProjection{ view * projection, texelWorldSize };
	}
} // namespace fangEngine::render
