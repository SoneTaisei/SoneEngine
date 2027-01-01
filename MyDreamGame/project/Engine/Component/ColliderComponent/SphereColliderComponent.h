#pragma once
#include "Component/ColliderComponent.h"

/// <summary>
/// スフィアコライダー（球体・円形の当たり判定）
/// </summary>
class SphereColliderComponent : public ColliderComponent {
public:
    SphereColliderComponent();
    ~SphereColliderComponent() override = default;

    /// <summary>
    /// 形状種別（Sphere）を取得する
    /// </summary>
    ColliderType GetColliderType() const override { return ColliderType::kSphere; }

    // --- 形状パラメータ ---
    void SetSphereRadius(float radius) { sphereRadius_ = radius; }
    void SetSphereOffset(const Vector3 &offset) { sphereOffset_ = offset; }
    float GetSphereRadius() const { return sphereRadius_; }
    Vector3 GetSphereOffset() const { return sphereOffset_; }

    /// <summary>
    /// ImGui上にスフィアコライダーの設定UIを表示する
    /// </summary>
    void DisplayImGui() override;

    /// <summary>
    /// Transformとオフセットを反映したワールド座標の2D AABBを取得する
    /// </summary>
    AABB2D GetAABB() const override;

    /// <summary>
    /// デバッグ用の球体ワイヤーフレームを描画する
    /// </summary>
    /// <param name="lineRenderer">描画に使用するLineRenderer（nullptr時は何もしない）</param>
    /// <param name="color">ワイヤーフレームの描画色（RGBA）</param>
    void DrawDebug(class LineRenderer *lineRenderer, const Vector4 &color) const override;

private:
    // 球の基準半径（Transformのスケールが乗算される）
    float sphereRadius_ = 1.0f;
    // オブジェクト中心からのオフセット座標
    Vector3 sphereOffset_{0.0f, 0.0f, 0.0f};
};
