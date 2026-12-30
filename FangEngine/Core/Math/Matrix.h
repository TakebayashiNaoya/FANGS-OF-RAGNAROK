/**
 * @file Matrix.h
 * @brief 4x4の行列の型と、その計算をまとめたファイル
 * 座標は左手系
 */
#pragma once
#include <DirectXMath.h>

#include "Core/Math/Vector.h"
#include "Core/Math/Quaternion.h"


namespace fangEngine::core
{
	/**
	 * @brief 4x4の行列
	 * ベクトルに左から掛けるため、a * bはaを先に当てる
	 */
	struct Matrix
	{
		DirectX::XMFLOAT4X4 elements{
			1.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 1.0f, 0.0f,
			0.0f, 0.0f, 0.0f, 1.0f
		}; // 行列の16個の数(最初は単位行列)

		static const Matrix IDENTITY; // 単位行列

		/** @brief 平行移動の行列を作る */
		static Matrix Translation(const Vector3& translation);
		/** @brief 拡大縮小の行列を作る */
		static Matrix Scaling(const Vector3& scale);
		/** @brief X軸の周りに回す行列を作る */
		static Matrix RotationX(float radians);
		/** @brief Y軸の周りに回す行列を作る */
		static Matrix RotationY(float radians);
		/** @brief Z軸の周りに回す行列を作る */
		static Matrix RotationZ(float radians);
		/** @brief クォータニオンと同じ回転の行列を作る */
		static Matrix Rotation(const Quaternion& rotation);
		/** @brief ビュー行列を作る */
		static Matrix LookAt(const Vector3& eye, const Vector3& target, const Vector3& up);
		/** @brief 透視投影の行列を作る */
		static Matrix Perspective(float verticalFieldOfView, float aspectRatio, float nearZ, float farZ);
		/** @brief 正射影の行列を作る */
		static Matrix Orthographic(float width, float height, float nearZ, float farZ);
	};

	inline constexpr Matrix Matrix::IDENTITY{};


	/** @brief DirectXMathの形に変える */
	inline DirectX::XMMATRIX ToXMMATRIX(const Matrix& matrix) { return DirectX::XMLoadFloat4x4(&matrix.elements); }

	/** @brief DirectXMathの形から戻す */
	inline Matrix ToMatrix(DirectX::FXMMATRIX matrix)
	{
		Matrix result{};
		DirectX::XMStoreFloat4x4(&result.elements, matrix);
		return result;
	}

	/** @brief 2つの行列を掛ける */
	inline Matrix operator*(const Matrix& a, const Matrix& b) { return ToMatrix(DirectX::XMMatrixMultiply(ToXMMATRIX(a), ToXMMATRIX(b))); }

	/** @brief 掛けた結果をaに入れる */
	inline Matrix& operator*=(Matrix& a, const Matrix& b) { return a = a * b; }

	/** @brief 逆行列を返す */
	inline Matrix Inverse(const Matrix& matrix) { return ToMatrix(DirectX::XMMatrixInverse(nullptr, ToXMMATRIX(matrix))); }

	/** @brief 転置行列を返す */
	inline Matrix Transpose(const Matrix& matrix) { return ToMatrix(DirectX::XMMatrixTranspose(ToXMMATRIX(matrix))); }

	/**
	 * @brief xを裏返した空間での同じ変換を返す
	 * @details 右手系の行列を左手系に直すときに使う。行と列のどちらか片方だけがxの6か所の符号を変える。
	 */
	inline Matrix MirrorX(const Matrix& matrix)
	{
		Matrix result = matrix;
		result.elements._12 = -result.elements._12;
		result.elements._13 = -result.elements._13;
		result.elements._14 = -result.elements._14;
		result.elements._21 = -result.elements._21;
		result.elements._31 = -result.elements._31;
		result.elements._41 = -result.elements._41;
		return result;
	}

	/** @brief 平行移動も当てて点を動かす */
	inline Vector3 TransformPoint(const Matrix& matrix, const Vector3& point)
	{
		return ToVector3(DirectX::XMVector3TransformCoord(ToXMVECTOR(point), ToXMMATRIX(matrix)));
	}

	/** @brief 平行移動は当てずに向きを動かす */
	inline Vector3 TransformDirection(const Matrix& matrix, const Vector3& direction)
	{
		return ToVector3(DirectX::XMVector3TransformNormal(ToXMVECTOR(direction), ToXMMATRIX(matrix)));
	}


	// 作るための関数
	inline Matrix Matrix::Translation(const Vector3& translation)
	{
		return ToMatrix(DirectX::XMMatrixTranslation(translation.x, translation.y, translation.z));
	}

	inline Matrix Matrix::Scaling(const Vector3& scale)
	{
		return ToMatrix(DirectX::XMMatrixScaling(scale.x, scale.y, scale.z));
	}

	inline Matrix Matrix::RotationX(float radians) { return ToMatrix(DirectX::XMMatrixRotationX(radians)); }
	inline Matrix Matrix::RotationY(float radians) { return ToMatrix(DirectX::XMMatrixRotationY(radians)); }
	inline Matrix Matrix::RotationZ(float radians) { return ToMatrix(DirectX::XMMatrixRotationZ(radians)); }

	inline Matrix Matrix::Rotation(const Quaternion& rotation)
	{
		return ToMatrix(DirectX::XMMatrixRotationQuaternion(ToXMVECTOR(rotation)));
	}

	inline Matrix Matrix::LookAt(const Vector3& eye, const Vector3& target, const Vector3& up)
	{
		return ToMatrix(DirectX::XMMatrixLookAtLH(ToXMVECTOR(eye), ToXMVECTOR(target), ToXMVECTOR(up)));
	}

	inline Matrix Matrix::Perspective(float verticalFieldOfView, float aspectRatio, float nearZ, float farZ)
	{
		return ToMatrix(DirectX::XMMatrixPerspectiveFovLH(verticalFieldOfView, aspectRatio, nearZ, farZ));
	}

	inline Matrix Matrix::Orthographic(float width, float height, float nearZ, float farZ)
	{
		return ToMatrix(DirectX::XMMatrixOrthographicLH(width, height, nearZ, farZ));
	}
} // namespace fangEngine::core
