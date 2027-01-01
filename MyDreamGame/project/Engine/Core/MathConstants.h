#pragma once
#include <numbers>

namespace MathConstants {
// 円周率（π）
inline constexpr float kPi = std::numbers::pi_v<float>;
// 2π（360度相当のラジアン）
inline constexpr float kTwoPi = 2.0f * kPi;
// π/2（90度相当のラジアン）
inline constexpr float kHalfPi = 0.5f * kPi;
// 度数法（deg）から弧度法（rad）への変換係数
inline constexpr float kDegToRad = kPi / 180.0f;
// 弧度法（rad）から度数法（deg）への変換係数
inline constexpr float kRadToDeg = 180.0f / kPi;
} // namespace MathConstants
