#pragma once
#include "Graphics/Camera.h"

/// <summary>
/// ImGui入力（右ドラッグ回転・中ドラッグ平行移動・ホイール前後移動）で操作できるデバッグ用カメラクラス
/// </summary>
class DebugCamera : public Camera {
public:
    /// <summary>
    /// 基底カメラを初期化し、リセット用の初期位置・角度を保存する
    /// </summary>
    /// <param name="kClientWidth">クライアント領域の幅（px）</param>
    /// <param name="kClientHeight">クライアント領域の高さ（px）</param>
    void Initialize(int kClientWidth, int kClientHeight) override;

    /// <summary>
    /// 入力を受け付けてデバッグカメラを更新する
    /// </summary>
    void Update() override { Update(true); }

    /// <summary>
    /// 入力許可フラグに応じて操作を処理し、カメラ行列を更新する
    /// </summary>
    /// <param name="allowInput">マウス操作入力を受け付けるか</param>
    void Update(bool allowInput) override;

private:
    // リセット用に記録しておく初期オイラー回転角（ラジアン）
    Vector3 initialRotation_;
    // リセット用に記録しておく初期ワールド座標
    Vector3 initialTranslation_;
};