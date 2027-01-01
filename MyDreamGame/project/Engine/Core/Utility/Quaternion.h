#pragma once

#include <cmath>
#include "Vector3.h"

/// <summary>
/// 3D空間の回転を表すクォータニオン（四元数）
/// </summary>
struct Quaternion {
    // 虚部X成分
    float x;
    // 虚部Y成分
    float y;
    // 虚部Z成分
    float z;
    // 実部W成分（単位クォータニオンの初期値は1.0）
    float w;

    Quaternion() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}
    Quaternion(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

    /// <summary>
    /// クォータニオンをオイラー角（X:Pitch, Y:Yaw, Z:Roll、ラジアン）に変換する
    /// </summary>
    Vector3 ToEulerAngles() const;

    /// <summary>
    /// 2つのクォータニオンの積（回転の合成）を計算する
    /// </summary>
    Quaternion operator*(const Quaternion& other) const;
};

/// <summary>
/// 2つのクォータニオン間を球面線形補間（最短経路）する
/// </summary>
/// <param name="q1">開始姿勢のクォータニオン</param>
/// <param name="q2">終了姿勢のクォータニオン</param>
/// <param name="t">補間係数（0.0〜1.0）</param>
Quaternion Slerp(const Quaternion& q1, const Quaternion& q2, float t);
