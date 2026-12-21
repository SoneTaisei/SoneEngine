#pragma once
#include <algorithm>
#include <cmath>
#include <string>

/// <summary>
/// 補間用のイージング種別
/// </summary>
enum class EasingType {
    Linear = 0,
    InQuad,
    OutQuad,
    InOutQuad,
    InCubic,
    OutCubic,
    InOutCubic,
    InQuart,
    OutQuart,
    InOutQuart,
    InSine,
    OutSine,
    InOutSine,
    InExpo,
    OutExpo,
    InOutExpo,
    InBack,
    OutBack,
    InOutBack,
    Count
};

namespace Easing {

constexpr float kPi = 3.14159265358979323846f;

/// <summary>
/// 正規化時間 t (0.0 ~ 1.0) を指定イージング関数で補間する
/// </summary>
inline float Evaluate(EasingType type, float t) {
    t = std::clamp(t, 0.0f, 1.0f);

    switch (type) {
    case EasingType::Linear:
        return t;

    case EasingType::InQuad:
        return t * t;
    case EasingType::OutQuad: {
        float inv = 1.0f - t;
        return 1.0f - inv * inv;
    }
    case EasingType::InOutQuad:
        return (t < 0.5f) ? (2.0f * t * t) : (1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) * 0.5f);

    case EasingType::InCubic:
        return t * t * t;
    case EasingType::OutCubic: {
        float inv = 1.0f - t;
        return 1.0f - inv * inv * inv;
    }
    case EasingType::InOutCubic:
        return (t < 0.5f) ? (4.0f * t * t * t) : (1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f);

    case EasingType::InQuart:
        return t * t * t * t;
    case EasingType::OutQuart: {
        float inv = 1.0f - t;
        return 1.0f - inv * inv * inv * inv;
    }
    case EasingType::InOutQuart:
        return (t < 0.5f) ? (8.0f * t * t * t * t) : (1.0f - std::pow(-2.0f * t + 2.0f, 4.0f) * 0.5f);

    case EasingType::InSine:
        return 1.0f - std::cos((t * kPi) * 0.5f);
    case EasingType::OutSine:
        return std::sin((t * kPi) * 0.5f);
    case EasingType::InOutSine:
        return -(std::cos(kPi * t) - 1.0f) * 0.5f;

    case EasingType::InExpo:
        return (t <= 0.0f) ? 0.0f : std::pow(2.0f, 10.0f * t - 10.0f);
    case EasingType::OutExpo:
        return (t >= 1.0f) ? 1.0f : 1.0f - std::pow(2.0f, -10.0f * t);
    case EasingType::InOutExpo:
        if (t <= 0.0f) return 0.0f;
        if (t >= 1.0f) return 1.0f;
        return (t < 0.5f)
            ? (std::pow(2.0f, 20.0f * t - 10.0f) * 0.5f)
            : ((2.0f - std::pow(2.0f, -20.0f * t + 10.0f)) * 0.5f);

    case EasingType::InBack: {
        constexpr float c1 = 1.70158f;
        constexpr float c3 = c1 + 1.0f;
        return c3 * t * t * t - c1 * t * t;
    }
    case EasingType::OutBack: {
        constexpr float c1 = 1.70158f;
        constexpr float c3 = c1 + 1.0f;
        float p = t - 1.0f;
        return 1.0f + c3 * p * p * p + c1 * p * p;
    }
    case EasingType::InOutBack: {
        constexpr float c1 = 1.70158f;
        constexpr float c2 = c1 * 1.525f;
        if (t < 0.5f) {
            return (std::pow(2.0f * t, 2.0f) * ((c2 + 1.0f) * 2.0f * t - c2)) * 0.5f;
        }
        return (std::pow(2.0f * t - 2.0f, 2.0f) * ((c2 + 1.0f) * (t * 2.0f - 2.0f) + c2) + 2.0f) * 0.5f;
    }

    default:
        return t;
    }
}

/// <summary>
/// 表示名およびシリアライズ用の名前を取得する
/// </summary>
inline const char* GetName(EasingType type) {
    switch (type) {
    case EasingType::Linear:     return "Linear";
    case EasingType::InQuad:     return "InQuad";
    case EasingType::OutQuad:    return "OutQuad";
    case EasingType::InOutQuad:  return "InOutQuad";
    case EasingType::InCubic:    return "InCubic";
    case EasingType::OutCubic:   return "OutCubic";
    case EasingType::InOutCubic: return "InOutCubic";
    case EasingType::InQuart:    return "InQuart";
    case EasingType::OutQuart:   return "OutQuart";
    case EasingType::InOutQuart: return "InOutQuart";
    case EasingType::InSine:     return "InSine";
    case EasingType::OutSine:    return "OutSine";
    case EasingType::InOutSine:  return "InOutSine";
    case EasingType::InExpo:     return "InExpo";
    case EasingType::OutExpo:    return "OutExpo";
    case EasingType::InOutExpo:  return "InOutExpo";
    case EasingType::InBack:     return "InBack";
    case EasingType::OutBack:    return "OutBack";
    case EasingType::InOutBack:  return "InOutBack";
    default:                     return "Linear";
    }
}

/// <summary>
/// 文字列から EasingType へ変換する
/// </summary>
inline EasingType FromName(const std::string& name) {
    for (int i = 0; i < static_cast<int>(EasingType::Count); ++i) {
        EasingType type = static_cast<EasingType>(i);
        if (name == GetName(type)) {
            return type;
        }
    }
    return EasingType::Linear;
}

} // namespace Easing
