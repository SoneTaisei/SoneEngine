#pragma once
#include <d3d12.h>
#include <list>
#include "Core/Utility/Utilityfunctions.h"

class Model;
class ModelCommon;

/// <summary>
/// 3Dモデル描画で共有するライト・カメラ・マテリアル定数バッファと描画前設定を管理するクラス
/// </summary>
class ModelCommon {
public:
    /// <summary>
    /// 共有定数バッファの生成・マップを行い、JSONからライティング設定を読み込む
    /// </summary>
    /// <param name="device">DirectX12デバイス（非所有、nullptr不可）</param>
    void Initialize(ID3D12Device *device);

    /// <summary>
    /// 3Dモデル描画用のルートシグネチャ・ディスクリプタヒープ・共通定数バッファをコマンドリストへ設定する
    /// </summary>
    void PreDraw();

    /// <summary>
    /// 登録されている全モデルを描画する
    /// </summary>
    /// <param name="viewProjectionMatrix">ビュー射影行列</param>
    void DrawAll(const Matrix4x4 &viewProjectionMatrix);

    // --- モデル登録管理 ---
    /// <summary>
    /// 描画対象モデルリストへモデルを登録する（非所有）
    /// </summary>
    void AddModel(Model *model);

    /// <summary>
    /// 描画対象モデルリストからモデルを解除する
    /// </summary>
    void RemoveModel(Model *model);

    /// <summary>
    /// 登録されているすべてのモデル参照をクリアする
    /// </summary>
    void ClearAll() { models_.clear(); }

    // --- ゲッター/セッター ---
    ID3D12Device *GetDevice() const { return device_; }
    ID3D12GraphicsCommandList *GetCommandList() const { return commandList_; }

    void SetCamera(const Matrix4x4 &cameraMatrix) {
        cameraMatrix_ = cameraMatrix;
    }

    DirectionalLight *GetDirectionalLight() { return mappedDirectionalLight_; }
    PointLight *GetPointLight() { return mappedPointLight_; }
    SpotLightGroup *GetSpotLightGroup() { return mappedSpotLightGroup_; }
    SpotLight *GetSpotLight() { return (mappedSpotLightGroup_ && mappedSpotLightGroup_->spotLightCount > 0) ? &mappedSpotLightGroup_->spotLights[0] : nullptr; }
    CameraForGPU *GetCamera() { return mappedCamera_; }
    
    void SetDirectionalLight(const DirectionalLight& light) {
        if (mappedDirectionalLight_) *mappedDirectionalLight_ = light;
    }
    void SetPointLight(const PointLight& light) {
        if (mappedPointLight_) *mappedPointLight_ = light;
    }
    void SetSpotLightGroup(const SpotLightGroup& group) {
        if (mappedSpotLightGroup_) *mappedSpotLightGroup_ = group;
    }
    void SetCamera(const CameraForGPU& cam) {
        if (mappedCamera_) *mappedCamera_ = cam;
    }
    
    // --- カスタムライティング上書き ---
    /// <summary>
    /// プレビューシーン等の専用ライト定数バッファGPUアドレスで標準ライトを一時的に上書きする
    /// </summary>
    void SetCustomLighting(D3D12_GPU_VIRTUAL_ADDRESS dirAddr, D3D12_GPU_VIRTUAL_ADDRESS pointAddr, D3D12_GPU_VIRTUAL_ADDRESS spotAddr) {
        customDirLightAddr_ = dirAddr;
        customPointLightAddr_ = pointAddr;
        customSpotLightAddr_ = spotAddr;
    }

    /// <summary>
    /// カスタムライトのGPUアドレス上書きを解除し、標準ライトバッファへ戻す
    /// </summary>
    void ClearCustomLighting() {
        customDirLightAddr_ = 0;
        customPointLightAddr_ = 0;
        customSpotLightAddr_ = 0;
    }

    D3D12_GPU_VIRTUAL_ADDRESS GetDirectionalLightGPUAddress() const {
        return customDirLightAddr_ != 0 ? customDirLightAddr_ : (directionalLightResource_ ? directionalLightResource_->GetGPUVirtualAddress() : 0);
    }
    D3D12_GPU_VIRTUAL_ADDRESS GetPointLightGPUAddress() const {
        return customPointLightAddr_ != 0 ? customPointLightAddr_ : (pointLightResource_ ? pointLightResource_->GetGPUVirtualAddress() : 0);
    }
    D3D12_GPU_VIRTUAL_ADDRESS GetSpotLightGPUAddress() const {
        return customSpotLightAddr_ != 0 ? customSpotLightAddr_ : (spotLightResource_ ? spotLightResource_->GetGPUVirtualAddress() : 0);
    }

    /// <summary>
    /// JSON設定ファイル（lighting_config.json）から平行光源・点光源・静的スポットライト設定を読み込む
    /// </summary>
    void LoadLightingConfig();

    /// <summary>
    /// JSONから読み込んだ静的スポットライト群を現在のGPU転送バッファ先頭へ復元する
    /// </summary>
    void RestoreStaticSpotLights();

    int32_t GetStaticSpotLightCount() const { return baseSpotLightCount_; }

private:
    // DirectX12デバイスへの非所有ポインタ（未初期化時はnullptr）
    ID3D12Device *device_ = nullptr;
    // 描画中のグラフィックスコマンドリストへの非所有ポインタ（PreDrawで更新、初期値nullptr）
    ID3D12GraphicsCommandList *commandList_ = nullptr;

    // 平行光源用GPU定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
    // マップ済み平行光源データへのポインタ（未初期化時はnullptr）
    DirectionalLight *mappedDirectionalLight_ = nullptr;

    // 点光源用GPU定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> pointLightResource_;
    // マップ済み点光源データへのポインタ（未初期化時はnullptr）
    PointLight *mappedPointLight_ = nullptr;

    // カメラ位置用GPU定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> cameraResource_;
    // マップ済みカメラデータへのポインタ（未初期化時はnullptr）
    CameraForGPU *mappedCamera_ = nullptr;

    // 共有デフォルトマテリアル用GPU定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    // マップ済みマテリアルデータへのポインタ（未初期化時はnullptr）
    Material *mappedMaterial_ = nullptr;

    // スポットライト群用GPU定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> spotLightResource_;
    // マップ済みスポットライト群データへのポインタ（未初期化時はnullptr）
    SpotLightGroup *mappedSpotLightGroup_ = nullptr;

    // 設定ファイルから読み込んだ静的スポットライトの基準配列
    SpotLight baseSpotLights_[kMaxSpotLights]{};
    // 有効な静的スポットライトの個数
    int32_t baseSpotLightCount_ = 0;

    // 登録されている描画対象モデルのリスト（非所有）
    std::list<Model *> models_;

    // カメラ行列（ワールド空間）
    Matrix4x4 cameraMatrix_ = TransformFunctions::MakeIdentity4x4();

    // カスタム平行光源のGPUアドレス上書き値（0で無効）
    D3D12_GPU_VIRTUAL_ADDRESS customDirLightAddr_ = 0;
    // カスタム点光源のGPUアドレス上書き値（0で無効）
    D3D12_GPU_VIRTUAL_ADDRESS customPointLightAddr_ = 0;
    // カスタムスポットライト群のGPUアドレス上書き値（0で無効）
    D3D12_GPU_VIRTUAL_ADDRESS customSpotLightAddr_ = 0;
};

