#pragma once
#include "Core/Utility/Utilityfunctions.h" // ViewProjection構造体の定義がある前提
#include <d3d12.h>
#include <wrl.h>

/// <summary>
/// ビュー行列とプロジェクション行列を合成し、GPU定数バッファとして保持・転送するクラス
/// </summary>
class ViewProjection {
public:
    /// <summary>
    /// 定数バッファを生成してCPUメモリへマップし、単位行列で初期化する
    /// </summary>
    /// <param name="device">DirectX12デバイス（非所有、nullptr不可）</param>
    void Initialize(ID3D12Device *device);

    /// <summary>
    /// ビュー行列とプロジェクション行列を乗算し、GPU転送用バッファを更新する
    /// </summary>
    /// <param name="view">ビュー行列</param>
    /// <param name="projection">プロジェクション行列</param>
    void UpdateMatrix(const Matrix4x4 &view, const Matrix4x4 &projection);

    // --- ゲッター ---
    ID3D12Resource *GetResource() const { return resource_.Get(); }
    D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const { return resource_->GetGPUVirtualAddress(); }

    /// <summary>
    /// CPU側での計算用に最新のビュー射影行列への参照を取得する
    /// </summary>
    const Matrix4x4 &GetMatrix() const { return mappedData_->viewProjectionMatrix; }

private:
    // ビュー射影行列を格納するGPU定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
    // GPU定数バッファにマップされた転送用データへのポインタ（未初期化時はnullptr）
    ViewProjectionData *mappedData_ = nullptr;
};