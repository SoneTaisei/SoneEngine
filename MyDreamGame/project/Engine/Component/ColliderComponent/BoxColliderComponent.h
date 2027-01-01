#pragma once
#include "Component/ColliderComponent.h"

/// <summary>
/// ボックスコライダー（直方体・AABB/OBBの当たり判定）
/// </summary>
class BoxColliderComponent : public ColliderComponent {
public:
    BoxColliderComponent();
    ~BoxColliderComponent() override = default;

    /// <summary>
    /// 現在のボックス形状種別（AABBまたはOBB）を取得する
    /// </summary>
    ColliderType GetColliderType() const override { return isOBB_ ? ColliderType::kOBB : ColliderType::kAABB; }
    void SetIsOBB(bool isOBB) { isOBB_ = isOBB; }

    // --- 形状パラメータ ---
    void SetBoxSize(const Vector3 &size) { boxSize_ = size; }
    void SetBoxOffset(const Vector3 &offset) { boxOffset_ = offset; }
    Vector3 GetBoxSize() const { return boxSize_; }
    Vector3 GetBoxOffset() const { return boxOffset_; }

    /// <summary>
    /// ImGui上にボックスコライダーの設定UIを表示する
    /// </summary>
    void DisplayImGui() override;

    /// <summary>
    /// Transformとオフセットを反映したワールド座標の2D AABBを取得する
    /// </summary>
    AABB2D GetAABB() const override;

    /// <summary>
    /// デバッグ用のAABB/OBBワイヤーフレームを描画する
    /// </summary>
    /// <param name="lineRenderer">描画に使用するLineRenderer（nullptr時は何もしない）</param>
    /// <param name="color">ワイヤーフレームの描画色（RGBA）</param>
    void DrawDebug(class LineRenderer *lineRenderer, const Vector4 &color) const override;

private:
    // ボックスの幅・高さ・奥行きの基準サイズ（ローカル空間、Transformのスケールが乗算される）
    Vector3 boxSize_{1.0f, 1.0f, 1.0f};
    // オブジェクト中心からのオフセット座標
    Vector3 boxOffset_{0.0f, 0.0f, 0.0f};
    // 回転を考慮するOBBとして扱うかのフラグ（false時はAABB）
    bool isOBB_ = false;
};
