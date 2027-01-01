#pragma once
#include "Core/Utility/Structs.h"

/// <summary>
/// ビュー行列および射影行列を計算し CameraManager へ通知するカメラ基底クラス
/// </summary>
class Camera {
public:
    Camera() = default;
    virtual ~Camera() = default;

    /// <summary>
    /// クライアント解像度を設定し、初期のビュー・射影行列を計算する
    /// </summary>
    /// <param name="kClientWidth">クライアント領域の幅（px）</param>
    /// <param name="kClientHeight">クライアント領域の高さ（px）</param>
    virtual void Initialize(int kClientWidth, int kClientHeight);

    /// <summary>
    /// 画面解像度を変更し、射影行列を再計算する
    /// </summary>
    /// <param name="kClientWidth">クライアント領域の幅（px）</param>
    /// <param name="kClientHeight">クライアント領域の高さ（px）</param>
    virtual void SetResolution(int kClientWidth, int kClientHeight);

    /// <summary>
    /// 毎フレームのカメラ更新処理を行う（派生クラスで実装）
    /// </summary>
    virtual void Update() {}

    /// <summary>
    /// 入力許可フラグ付きの毎フレーム更新処理を行う
    /// </summary>
    /// <param name="allowInput">カメラ操作入力を受け付けるか</param>
    virtual void Update(bool allowInput) { (void)allowInput; Update(); }

    /// <summary>
    /// 現在の姿勢と射影設定からビュー・射影行列を再計算し CameraManager へ反映する
    /// </summary>
    virtual void UpdateMatrix();

    // --- ゲッター ---
    const Matrix4x4 &GetViewMatrix() const { return viewMatrix_; }
    const Matrix4x4 &GetProjectionMatrix() const { return projectionMatrix_; }
    const Vector3 &GetRotation() const { return transform_.rotate; }
    const Vector3 &GetTranslation() const { return transform_.translate; }
    float GetFov() const { return fov_; }
    float GetNearClip() const { return nearClip_; }
    float GetFarClip() const { return farClip_; }
    int GetClientWidth() const { return kClientWidth_; }
    int GetClientHeight() const { return kClientHeight_; }

    // --- セッター ---
    void SetViewMatrix(const Matrix4x4 &viewMatrix) { viewMatrix_ = viewMatrix; }
    void SetProjectionMatrix(const Matrix4x4 &projectionMatrix) { projectionMatrix_ = projectionMatrix; }
    void SetRotation(const Vector3 &rotation) { transform_.rotate = rotation; }
    void SetTranslation(const Vector3 &translation) { transform_.translate = translation; }
    void SetFov(float fov) { fov_ = fov; }
    void SetNearClip(float nearClip) { nearClip_ = nearClip; }
    void SetFarClip(float farClip) { farClip_ = farClip; }

private:
    // カメラのワールド姿勢（scale, rotate[rad], translate）
    EulerTransform transform_ = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -5.0f} };

    // ビュー変換行列
    Matrix4x4 viewMatrix_;
    // 射影変換行列
    Matrix4x4 projectionMatrix_;

    // アスペクト比算出用のクライアント横幅（px）
    int kClientWidth_ = 1280;
    // アスペクト比算出用のクライアント縦幅（px）
    int kClientHeight_ = 720;
    // 垂直視野角（ラジアン）
    float fov_ = 0.45f;
    // ニアクリップ距離（ワールド単位）
    float nearClip_ = 0.1f;
    // ファークリップ距離（ワールド単位）
    float farClip_ = 1000.0f;
};