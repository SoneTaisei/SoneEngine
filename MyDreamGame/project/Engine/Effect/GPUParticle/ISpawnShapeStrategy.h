#pragma once
#include <random>
#include <numbers>
#include <cmath>
#include "GPUParticleData.h"

// 発生形状の計算用インターフェース(Strategyの親)
class ISpawnShapeStrategy {
public:
    virtual ~ISpawnShapeStrategy() = default;

    // エミッター中心からのオフセット座標を計算して返す
    virtual Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const = 0;
};

// 発生形状：点
class PointSpawnShape : public ISpawnShapeStrategy {
public:
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        return {0.0f, 0.0f, 0.0f};
    }
};

// 発生形状：球
class SphereSpawnShape : public ISpawnShapeStrategy {
public:
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        std::uniform_real_distribution<float> distMinus1To1(-1.0f, 1.0f);

        // 水平方向の角度
        float theta = dist01(rng) * 2.0f * std::numbers::pi_v<float>;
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

// 発生形状：直方体
class BoxSpawnShape : public ISpawnShapeStrategy {
public:
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        std::uniform_real_distribution<float> distMinus1To1(-1.0f, 1.0f);
        // 直方体の各軸方向のランダムなオフセットを計算
        return {
            distMinus1To1(rng) * data.shapeBoxSize.x * 0.5f,
            distMinus1To1(rng) * data.shapeBoxSize.y * 0.5f,
            distMinus1To1(rng) * data.shapeBoxSize.z * 0.5f};
    }
};

// 発生形状：円錐
class ConeSpawnShape : public ISpawnShapeStrategy {
public:
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        float theta = dist01(rng) * 2.0f * std::numbers::pi_v<float>;
        float r = std::sqrt(dist01(rng)) * data.shapeConeRadius;
        // 円錐の各軸方向のランダムなオフセットを計算
        return {r * std::cos(theta), 0.0f, r * std::sin(theta)};
    }
};

// 発生形状：リング
class RingSpawnShape : public ISpawnShapeStrategy {
public:
    Vector3 CalculateOffset(const GPUParticleEmitterData &data, std::mt19937 &rng) const override {
        std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
        float theta = dist01(rng) * 2.0f * std::numbers::pi_v<float>;
        // リングの各軸方向のランダムなオフセットを計算
        return {data.shapeRadius * std::cos(theta), 0.0f, data.shapeRadius * std::sin(theta)};
    }
};
