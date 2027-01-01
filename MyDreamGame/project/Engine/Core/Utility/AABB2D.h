#pragma once

/// <summary>
/// XY平面上の2D軸平行境界ボックス（AABB）
/// </summary>
struct AABB2D {
    // 左端のX座標
    float left = 0.0f;
    // 上端のY座標（Y軸上向き前提でbottom以上）
    float top = 0.0f;
    // 右端のX座標
    float right = 0.0f;
    // 下端のY座標
    float bottom = 0.0f;

    /// <summary>
    /// 他のAABBと厳密に重なっているか判定する（辺が接しているだけならfalse）
    /// </summary>
    bool Intersects(const AABB2D &other) const {
        return right > other.left && left < other.right &&
               top > other.bottom && bottom < other.top;
    }

    /// <summary>
    /// 他のAABBと境界接触を含めて重なっているか判定する（従来のPlayerPhysics::CheckAABBCollision相当）
    /// </summary>
    bool IntersectsInclusive(const AABB2D &other) const {
        return !(right < other.left || left > other.right ||
                 top < other.bottom || bottom > other.top);
    }
};