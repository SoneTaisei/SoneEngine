#pragma once
#include "Core/Utility/Structs.h"
#include <d3d12.h>
#include <wrl.h>

/// <summary>
/// 現在アクティブなカメラの行列・位置情報とGPU定数バッファを管理するシングルトンクラス
/// </summary>
class CameraManager {
public:
    static CameraManager *GetInstance() {
        static CameraManager instance;
        return &instance;
    }

    /// <summary>
    /// GPU側へカメラ座標を渡すための定数バッファリソースを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// アクティブカメラの位置・ビュー行列・射影行列を更新し、GPU定数バッファへ転送する
    /// </summary>
    void SetCameraInfo(const Vector3 &pos, const Matrix4x4 &view, const Matrix4x4 &projection) {
        cameraPos_ = pos;
        viewMatrix_ = view;
        projectionMatrix_ = projection;
        UpdateBuffer();
    }

    /// <summary>
    /// カリング判定専用のカメラ行列（デバッグ俯瞰時等に描画カメラと分離する場合）を設定する
    /// </summary>
    void SetCullingCameraInfo(const Matrix4x4& view, const Matrix4x4& projection) {
        cullingViewMatrix_ = view;
        cullingProjectionMatrix_ = projection;
        useCullingCamera_ = true;
    }

    /// <summary>
    /// カリング専用カメラ設定を解除し、通常カメラの行列を使う状態に戻す
    /// </summary>
    void ClearCullingCameraInfo() {
        useCullingCamera_ = false;
    }

    // --- ゲッター ---
    const Vector3 &GetCameraPos() const { return cameraPos_; }
    const Matrix4x4 &GetViewMatrix() const { return viewMatrix_; }
    const Matrix4x4 &GetProjectionMatrix() const { return projectionMatrix_; }
    
    // --- カリング判定用ゲッター ---
    const Matrix4x4 &GetCullingViewMatrix() const { return useCullingCamera_ ? cullingViewMatrix_ : viewMatrix_; }
    const Matrix4x4 &GetCullingProjectionMatrix() const { return useCullingCamera_ ? cullingProjectionMatrix_ : projectionMatrix_; }

    /// <summary>
    /// GPU定数バッファの仮想アドレスを返す（未初期化時は0）
    /// </summary>
    D3D12_GPU_VIRTUAL_ADDRESS GetCameraGPUAddress() const { 
        if(!cameraResource_) return 0;
        return cameraResource_->GetGPUVirtualAddress(); 
    }

private:
    CameraManager() = default;
    void UpdateBuffer();

    // アクティブカメラのワールド座標
    Vector3 cameraPos_{};
    // 現在のビュー変換行列
    Matrix4x4 viewMatrix_{};
    // 現在の射影変換行列
    Matrix4x4 projectionMatrix_{};

    // カリング判定用に分離設定されたビュー行列
    Matrix4x4 cullingViewMatrix_{};
    // カリング判定用に分離設定された射影行列
    Matrix4x4 cullingProjectionMatrix_{};
    // カリング判定に分離用カメラ行列を使うかのフラグ
    bool useCullingCamera_ = false;

    // シェーダーへカメラ座標を送る定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> cameraResource_;
    // 定数バッファへのマップ済みポインタ
    CameraForGPU* mappedCamera_ = nullptr;
};