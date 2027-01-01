#pragma once
#include "Graphics/Camera.h"

/// <summary>
/// 2Dマップエディタ上でズームおよび平行移動（パン）を行う正射影カメラクラス
/// </summary>
class MapEditorCamera : public Camera {
public:
    /// <summary>
    /// 初期位置・ズーム倍率を設定して正射影行列を初期化する
    /// </summary>
    void Initialize(int kClientWidth, int kClientHeight) override;
    void Update() override { Update(true); }

    /// <summary>
    /// 入力許可時にマウスホイールでズーム、中/右ドラッグでパンを行い行列を更新する
    /// </summary>
    /// <param name="allowInput">マウス操作入力を受け付けるか</param>
    void Update(bool allowInput) override;

    /// <summary>
    /// ズーム倍率に応じた正射影行列を計算し CameraManager へ反映する
    /// </summary>
    void UpdateMatrix() override;
    
    /// <summary>
    /// 現在のズーム倍率（1ワールド単位あたりのピクセル数）を取得する
    /// </summary>
    float GetZoom() const { return zoom_; }

private:
    // 1ワールド単位（1マス）あたりのピクセル数（ズーム倍率）
    float zoom_ = 32.0f;
    // 初期ワールド座標の記録用
    Vector3 initialTranslation_;
};
