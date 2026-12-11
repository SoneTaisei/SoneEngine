#pragma once
#include "IComponent.h"
#include "Core/Utility/Structs.h"

/// <summary>
/// オブジェクトの位置・回転・スケールと親子関係を管理し、ワールド行列を計算するコンポーネント
/// </summary>
class TransformComponent : public IComponent {
public:
    TransformComponent() = default;
    ~TransformComponent() override = default;

    /// <summary>
    /// 初期状態のワールド行列を構築する
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// 変更フラグが立っている場合のみワールド行列を再計算する
    /// </summary>
    void Update() override;

    /// <summary>
    /// ImGui上にトランスフォーム編集および対称反転UIを表示する
    /// </summary>
    void DisplayImGui() override;

    /// <summary>
    /// ローカル変換と親のワールド行列から最新のワールド行列を即座に計算する
    /// </summary>
    void UpdateMatrix();

    // --- セッター ---
    void SetPosition(const Vector3& pos) { transform_.translate = pos; isDirty_ = true; }
    void SetRotation(const Vector3& rot) { transform_.rotate = rot; isDirty_ = true; }
    void SetScale(const Vector3& scale) { transform_.scale = scale; isDirty_ = true; }
    /// <summary>
    /// 親トランスフォームを設定し、次回の行列更新で階層変換を反映させる
    /// </summary>
    /// <param name="parent">親コンポーネントのポインタ（非所有、解除時はnullptr）</param>
    void SetParent(TransformComponent* parent) { parent_ = parent; isDirty_ = true; }

    // --- ゲッター ---
    const Vector3& GetPosition() const { return transform_.translate; }
    const Vector3& GetRotation() const { return transform_.rotate; }
    const Vector3& GetScale() const { return transform_.scale; }
    const EulerTransform& GetTransform() const { return transform_; }
    const Matrix4x4& GetWorldMatrix() const { return worldMatrix_; }

private:
    // ローカル変換情報（スケール・回転[rad]・座標）
    EulerTransform transform_{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };

    // 親の変換を含む最終的なワールド行列
    Matrix4x4 worldMatrix_{};

    // 親トランスフォームへの参照（非所有、未設定時はnullptr）
    TransformComponent* parent_ = nullptr;

    // 値が変わったときだけ行列を再計算するためのフラグ（trueなら次のUpdateで再計算）
    bool isDirty_ = true;
};
