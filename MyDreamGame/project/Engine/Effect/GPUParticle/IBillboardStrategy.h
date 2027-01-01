#pragma once
#include <algorithm>
#include <cmath>
#include "Core/Utility/TransformFunctions.h"
#include "Core/MathConstants.h"

/// <summary>
/// パーティクルのビルボード行列計算を行うStrategy基底インターフェース
/// </summary>
class IBillboardStrategy {
public:
    virtual ~IBillboardStrategy() = default;

    /// <summary>
    /// パーティクルループ前にフレーム単位のビルボード基準行列を準備する
    /// </summary>
    /// <param name="cameraMatrix">カメラのワールド行列</param>
    virtual void Prepare(const Matrix4x4 &cameraMatrix) {}

    /// <summary>
    /// 1パーティクルのスケール・回転・ビルボード変換を合成した姿勢行列を返す
    /// </summary>
    virtual Matrix4x4 CalculateStateMatrix(
        const Matrix4x4 &localMat,
        const Vector3 &scale,
        const Vector3 &velocity,
        float stretchFactor) const = 0;
};

/// <summary>
/// ビルボード化を行わずローカル姿勢をそのまま使うStrategy
/// </summary>
class NoneBillboard : public IBillboardStrategy {
public:
    /// <summary>
    /// ローカル行列をそのまま返す
    /// </summary>
    Matrix4x4 CalculateStateMatrix(
        const Matrix4x4 &localMat,
        const Vector3 &scale,
        const Vector3 &velocity,
        float stretchFactor) const override {
        // ビルボード化しないため、パーティクル自身のローカル行列をそのまま返す
        return localMat;
    }
};

/// <summary>
/// カメラの向きに全軸で正対するビルボードStrategy
/// </summary>
class AllAxisBillboard : public IBillboardStrategy {
public:
    /// <summary>
    /// カメラ回転から平行移動成分を除いた全軸ビルボード行列を作成する
    /// </summary>
    void Prepare(const Matrix4x4 &cameraMatrix) override {
        // カメラの向きに完全追従 (Y180度反転 + カメラ回転)
        Matrix4x4 backToFrontMatrix = TransformFunctions::MakeRoteYMatrix(MathConstants::kPi);
        billboardMatrix_ = TransformFunctions::Multiply(backToFrontMatrix, cameraMatrix);
        // 平行移動成分を0にして回転成分だけ取り出す
        billboardMatrix_.m[3][0] = 0.0f;
        billboardMatrix_.m[3][1] = 0.0f;
        billboardMatrix_.m[3][2] = 0.0f;
    }

    /// <summary>
    /// ローカル行列に全軸ビルボード回転を合成する
    /// </summary>
    Matrix4x4 CalculateStateMatrix(
        const Matrix4x4 &localMat,
        const Vector3 &scale,
        const Vector3 &velocity,
        float stretchFactor) const override {
        // パーティクル自身のローカル行列にビルボード回転を掛ける
        return TransformFunctions::Multiply(localMat, billboardMatrix_);
    }

private:
    // フレーム内で使い回す全軸ビルボード回転行列
    Matrix4x4 billboardMatrix_ = TransformFunctions::MakeIdentity4x4();
};

/// <summary>
/// Y軸回りのみカメラ方向へ追従するビルボードStrategy
/// </summary>
class YAxisBillboard : public IBillboardStrategy {
public:
    /// <summary>
    /// カメラの前方ベクトルからY軸回転のみのビルボード行列を作成する
    /// </summary>
    void Prepare(const Matrix4x4 &cameraMatrix) override {
        // Y軸のみ回転
        float camForwardX = cameraMatrix.m[2][0];
        float camForwardZ = cameraMatrix.m[2][2];
        float angleY = std::atan2(camForwardX, camForwardZ);
        billboardMatrix_ = TransformFunctions::MakeRoteYMatrix(angleY + MathConstants::kPi);
    }

    /// <summary>
    /// ローカル行列にY軸ビルボード回転を合成する
    /// </summary>
    Matrix4x4 CalculateStateMatrix(
        const Matrix4x4 &localMat,
        const Vector3 &scale,
        const Vector3 &velocity,
        float stretchFactor) const override {
        // パーティクル自身のローカル行列にビルボード回転を掛ける
        return TransformFunctions::Multiply(localMat, billboardMatrix_);
    }

private:
    // フレーム内で使い回すY軸ビルボード回転行列
    Matrix4x4 billboardMatrix_ = TransformFunctions::MakeIdentity4x4();
};

/// <summary>
/// 進行速度ベクトルの向きへパーティクルを引き伸ばして整列させるStrategy
/// </summary>
class VelocityStretchBillboard : public IBillboardStrategy {
public:
    /// <summary>
    /// 速度方向へY軸を揃え、速度に応じた引き伸ばしスケールを適用する
    /// </summary>
    Matrix4x4 CalculateStateMatrix(
        const Matrix4x4 &localMat,
        const Vector3 &scale,
        const Vector3 &velocity,
        float stretchFactor) const override {
        // 進行方向ストレッチ
        float speed = std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);
        Vector3 dir = (speed > 0.0001f) ? Vector3{velocity.x / speed, velocity.y / speed, velocity.z / speed} : Vector3{0.0f, 1.0f, 0.0f};

        // Y軸を速度方向に揃える回転
        Vector3 up = {0.0f, 1.0f, 0.0f};
        Vector3 axis = {up.y * dir.z - up.z * dir.y, up.z * dir.x - up.x * dir.z, up.x * dir.y - up.y * dir.x};
        float dot = up.x * dir.x + up.y * dir.y + up.z * dir.z;
        float axisLen = std::sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);

        Matrix4x4 alignMat = TransformFunctions::MakeIdentity4x4();
        if (axisLen > 0.0001f) {
            axis = {axis.x / axisLen, axis.y / axisLen, axis.z / axisLen};
            float angle = std::acos(std::clamp(dot, -1.0f, 1.0f));
            // 任意軸回転
            float c = std::cos(angle), s = std::sin(angle), oc = 1.0f - c;
            alignMat.m[0][0] = oc * axis.x * axis.x + c;
            alignMat.m[0][1] = oc * axis.x * axis.y - axis.z * s;
            alignMat.m[0][2] = oc * axis.x * axis.z + axis.y * s;
            alignMat.m[1][0] = oc * axis.x * axis.y + axis.z * s;
            alignMat.m[1][1] = oc * axis.y * axis.y + c;
            alignMat.m[1][2] = oc * axis.y * axis.z - axis.x * s;
            alignMat.m[2][0] = oc * axis.x * axis.z - axis.y * s;
            alignMat.m[2][1] = oc * axis.y * axis.z + axis.x * s;
            alignMat.m[2][2] = oc * axis.z * axis.z + c;
        }

        float stretch = 1.0f + speed * stretchFactor;
        Matrix4x4 stretchScale = TransformFunctions::MakeScaleMatrix({scale.x, scale.y * stretch, scale.z});

        return TransformFunctions::Multiply(stretchScale, alignMat);
    }
};

