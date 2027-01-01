#pragma once
#include "Vector3.h"
#include "Matrix4x4.h"
#include "Vector4.h"
#include "Quaternion.h"
#include <array>

/// <summary>
/// 4x4行列で3次元方向ベクトルを変換する（平行移動成分は無視）
/// </summary>
inline Vector3 operator*(const Matrix4x4& mat, const Vector3& vec) {
	Vector3 result;
	// 座標変換ではなく方向ベクトルとして計算（w=0相当）
	result.x = vec.x * mat.m[0][0] + vec.y * mat.m[1][0] + vec.z * mat.m[2][0];
	result.y = vec.x * mat.m[0][1] + vec.y * mat.m[1][1] + vec.z * mat.m[2][1];
	result.z = vec.x * mat.m[0][2] + vec.y * mat.m[1][2] + vec.z * mat.m[2][2];
	return result;
}

/// <summary>
/// 4x4行列同士を乗算する
/// </summary>
inline Matrix4x4 operator*(const Matrix4x4& m1, const Matrix4x4& m2) {
	Matrix4x4 result = {};

	for (int row = 0; row < 4; ++row) {
		for (int col = 0; col < 4; ++col) {
			result.m[row][col] =
				m1.m[row][0] * m2.m[0][col] +
				m1.m[row][1] * m2.m[1][col] +
				m1.m[row][2] * m2.m[2][col] +
				m1.m[row][3] * m2.m[3][col];
		}
	}

	return result;
}

/// <summary>
/// 座標変換行列やベクトル演算を提供するユーティリティクラス
/// </summary>
class TransformFunctions {
public:
	/// <summary>
	/// X軸周りの回転行列を作成する
	/// </summary>
	/// <param name="radian">回転角（ラジアン）</param>
	static Matrix4x4 MakeRoteXMatrix(float radian);

	/// <summary>
	/// Y軸周りの回転行列を作成する
	/// </summary>
	/// <param name="radian">回転角（ラジアン）</param>
	static Matrix4x4 MakeRoteYMatrix(float radian);

	/// <summary>
	/// Z軸周りの回転行列を作成する
	/// </summary>
	/// <param name="radian">回転角（ラジアン）</param>
	static Matrix4x4 MakeRoteZMatrix(float radian);

	/// <summary>
	/// 平行移動行列を作成する
	/// </summary>
	static Matrix4x4 MakeTranslateMatrix(const Vector3& translate);

	/// <summary>
	/// 拡大縮小行列を作成する
	/// </summary>
	static Matrix4x4 MakeScaleMatrix(const Vector3& scale);

	/// <summary>
	/// 4x4変換行列を用いて3次元座標を同次座標変換する
	/// </summary>
	static Vector3 EulerTransform(const Vector3& vector, const Matrix4x4& matrix);

	/// <summary>
	/// 拡縮・オイラー角回転・平行移動からアフィン変換行列を作成する
	/// </summary>
	/// <param name="scale">拡大縮小率</param>
	/// <param name="rotate">各軸の回転角（ラジアン）</param>
	/// <param name="translate">平行移動量</param>
	static Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate);

	/// <summary>
	/// クォータニオンから回転行列を作成する
	/// </summary>
	static Matrix4x4 MakeRotateMatrix(const Quaternion& quaternion);

	/// <summary>
	/// 拡縮・クォータニオン回転・平行移動からアフィン変換行列を作成する
	/// </summary>
	static Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Quaternion& rotate, const Vector3& translate);

	/// <summary>
	/// 2つの4x4行列を加算する
	/// </summary>
	static Matrix4x4 Add(const Matrix4x4& matrix1, const Matrix4x4& matrix2);

	/// <summary>
	/// 2つの3次元ベクトルを加算する
	/// </summary>
	static Vector3 AddV(const Vector3 a, const Vector3 b);

	/// <summary>
	/// 2つの4x4行列を減算する
	/// </summary>
	static Matrix4x4 Subtract(const Matrix4x4& matrix1, const Matrix4x4& matrix2);

	/// <summary>
	/// 2つの3次元ベクトルを減算する
	/// </summary>
	static Vector3 SubtractV(const Vector3& a, const Vector3& b);

	/// <summary>
	/// 2つの4x4行列を乗算する
	/// </summary>
	static Matrix4x4 Multiply(const Matrix4x4& matrix1, const Matrix4x4& matrix2);

	/// <summary>
	/// 3次元ベクトルをスカラー倍する
	/// </summary>
	static Vector3 MultiplyV(float scalar, Vector3 vector);

	/// <summary>
	/// 4x4行列の逆行列を求める
	/// </summary>
	static Matrix4x4 Inverse(const Matrix4x4& matrix);

	/// <summary>
	/// 4x4行列の転置行列を求める
	/// </summary>
	static Matrix4x4 Transpose(const Matrix4x4& matrix);

	/// <summary>
	/// 4x4の単位行列を作成する
	/// </summary>
	static Matrix4x4 MakeIdentity4x4();

	/// <summary>
	/// 2つの3次元ベクトルの外積を求める
	/// </summary>
	static Vector3 Cross(const Vector3& v1, const Vector3& v2);

	/// <summary>
	/// 透視投影行列を作成する
	/// </summary>
	/// <param name="fovY">垂直視野角（ラジアン）</param>
	/// <param name="aspectRatio">アスペクト比（幅 / 高さ）</param>
	/// <param name="nearClip">ニアクリップ距離</param>
	/// <param name="farClip">ファークリップ距離</param>
	static Matrix4x4 MakePerspectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip);

	/// <summary>
	/// 正射影行列を作成する
	/// </summary>
	static Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip);

	/// <summary>
	/// ビューポート変換行列を作成する
	/// </summary>
	static Matrix4x4 MakeViewportMatrix(float left, float top, float width, float height, float minDepth, float maxDepth);

	/// <summary>
	/// 3次元ベクトルを正規化する
	/// </summary>
	static Vector3 Normalize(Vector3 v);

	/// <summary>
	/// 2つの3次元ベクトルを線形補間する
	/// </summary>
	/// <param name="v1">開始ベクトル</param>
	/// <param name="v2">終了ベクトル</param>
	/// <param name="t">補間係数（0.0〜1.0）</param>
	static Vector3 Lerp(const Vector3& v1, const Vector3& v2, float t);

	/// <summary>
	/// オイラー角回転と位置座標からビュー行列を作成する
	/// </summary>
	/// <param name="rotate">カメラの回転角（ラジアン）</param>
	/// <param name="translate">カメラのワールド座標</param>
	static Matrix4x4 MakeViewMatrix(const Vector3& rotate, const Vector3& translate);

	// --- 視錐台カリング (Frustum Culling) ---

	/// <summary>
	/// ビュー・プロジェクション行列から視錐台を構成する6枚の平面を抽出する
	/// </summary>
	/// <param name="viewProjection">ビュー・プロジェクション行列</param>
	/// <param name="planes">抽出された6枚の平面方程式係数（出力）</param>
	static void ExtractFrustumPlanes(const Matrix4x4& viewProjection, std::array<Vector4, 6>& planes);

	/// <summary>
	/// 境界球が視錐台の内側に含まれているか判定する
	/// </summary>
	/// <param name="center">境界球の中心座標（ワールド座標）</param>
	/// <param name="radius">境界球の半径</param>
	/// <param name="planes">視錐台の6平面</param>
	/// <returns>一部でも視錐台内にある場合はtrue</returns>
	static bool IsSphereInFrustum(const Vector3& center, float radius, const std::array<Vector4, 6>& planes);

};
