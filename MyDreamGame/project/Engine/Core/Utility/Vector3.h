#pragma once

/// <summary>
/// 3次元ベクトル構造体
/// </summary>
struct Vector3 {
	// X成分
	float x;
	// Y成分
	float y;
	// Z成分
	float z;

	/// <summary>
	/// ベクトルをスカラー倍する
	/// </summary>
	Vector3 operator*(float scalar) const {
		return { x * scalar, y * scalar, z * scalar };
	}

	

	/// <summary>
	/// ベクトルをスカラーで除算する
	/// </summary>
	Vector3 operator/(float scalar) const {
		return { x / scalar, y / scalar, z / scalar };
	}

	/// <summary>
	/// ベクトル同士を加算する
	/// </summary>
	Vector3 operator+(const Vector3 &other) const {
		return { x + other.x, y + other.y, z + other.z };
	}

	/// <summary>
	/// ベクトル同士を減算する
	/// </summary>
	Vector3 operator-(const Vector3 &other) const {
		return { x - other.x, y - other.y, z - other.z };
	}

	/// <summary>
	/// 別のベクトルを加算代入する
	/// </summary>
	Vector3 &operator+=(const Vector3 &other) {
		x += other.x; y += other.y; z += other.z;
		return *this;
	}

	/// <summary>
	/// 別のベクトルを減算代入する
	/// </summary>
	Vector3 &operator-=(const Vector3 &other) {
		x -= other.x; y -= other.y; z -= other.z;
		return *this;
	}
};

/// <summary>
/// 左側がスカラー値の乗算演算子
/// </summary>
inline Vector3 operator*(float scalar, const Vector3 &vec) {
    return vec * scalar;
}
