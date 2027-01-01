#pragma once
#include <random>
#include <cmath>
#include "GPUParticleData.h"
#include "Core/MathConstants.h"

/// <summary>
/// パーティクルの発生位置オフセットを計算するStrategy基底インターフェース
/// </summary>
class ISpawnShapeStrategy {
public:
    virtual ~ISpawnShapeStrategy() = default;

    /// <summary>
    /// エミッター中心からのローカル発生オフセット座標を計算して返す
    /// </summary>
    virtual Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const = 0;
};

/// <summary>
/// 発生形状：点（原点に発生）
/// </summary>
class PointSpawnShape : public ISpawnShapeStrategy {
public:
    /// <summary>
    /// ゼロベクトルを返す
    /// </summary>
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        return {0.0f, 0.0f, 0.0f};
    }
};

/// <summary>
/// 発生形状：球（半径 shapeRadius の球体内部に一様分布）
/// </summary>
class SphereSpawnShape : public ISpawnShapeStrategy {
public:
    /// <summary>
    /// 球体内部のランダムなオフセット座標を返す
    /// </summary>
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        std::uniform_real_distribution<float> distMinus1To1(-1.0f, 1.0f);

        // 水平方向の角度
        float theta = dist01(rng) * MathConstants::kTwoPi;
        // 垂直方向の角度
        float phi = std::acos(distMinus1To1(rng));
        // 中心からの距離
        float r = std::cbrt(dist01(rng)) * data.shapeRadius;

        // 球面座標 (r, theta, phi) を直交座標 (x, y, z) に変換
        return {
            r * std::sin(phi) * std::cos(theta),
            r * std::sin(phi) * std::sin(theta),
            r * std::cos(phi)};
    }
};

/// <summary>
/// 発生形状：直方体（shapeBoxSize の範囲内に一様分布）
/// </summary>
class BoxSpawnShape : public ISpawnShapeStrategy {
public:
    /// <summary>
    /// 直方体内部のランダムなオフセット座標を返す
    /// </summary>
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        std::uniform_real_distribution<float> distMinus1To1(-1.0f, 1.0f);
        // 直方体の各軸方向のランダムなオフセットを計算
        return {
            distMinus1To1(rng) * data.shapeBoxSize.x * 0.5f,
            distMinus1To1(rng) * data.shapeBoxSize.y * 0.5f,
            distMinus1To1(rng) * data.shapeBoxSize.z * 0.5f};
    }
};

/// <summary>
/// 発生形状：円錐底面（XZ平面上の円内に分布）
/// </summary>
class ConeSpawnShape : public ISpawnShapeStrategy {
public:
    /// <summary>
    /// 円錐底面内のランダムなオフセット座標を返す
    /// </summary>
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        float theta = dist01(rng) * MathConstants::kTwoPi;
        float r = std::sqrt(dist01(rng)) * data.shapeConeRadius;
        // 円錐の各軸方向のランダムなオフセットを計算
        return {r * std::cos(theta), 0.0f, r * std::sin(theta)};
    }
};

/// <summary>
/// 発生形状：リング（XZ平面上の円周上に分布）
/// </summary>
class RingSpawnShape : public ISpawnShapeStrategy {
public:
    /// <summary>
    /// リング円周上のランダムなオフセット座標を返す
    /// </summary>
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        float theta = dist01(rng) * MathConstants::kTwoPi;
        // リングの各軸方向のランダムなオフセットを計算
        return {data.shapeRadius * std::cos(theta), 0.0f, data.shapeRadius * std::sin(theta)};
    }
};
