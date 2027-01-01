#pragma once
#include "Core/Utility/Structs.h"
#include <d3d12.h>
#include <wrl.h>

/// <summary>
/// キューブマップテクスチャを用いた背景スカイボックスの構築・更新・描画を行うクラス
/// </summary>
class Skybox {
public:
    /// <summary>
    /// 箱メッシュの頂点・インデックスバッファと各種定数バッファを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    /// <param name="textureHandle">使用するキューブマップテクスチャのハンドル</param>
    void Initialize(ID3D12Device *device, uint32_t textureHandle);

    /// <summary>
    /// CameraManager の最新行列と視差・回転設定から WVP 定数バッファを更新する
    /// </summary>
    void Update();

    /// <summary>
    /// Skybox 専用パイプラインを設定してキューブマップ背景を描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// スカイボックスの乗算カラー（明るさ等）を設定する
    /// </summary>
    void SetColor(const Vector4& color) { if(mappedMaterial_) mappedMaterial_->color = color; }

    // --- カメラ連動・視差設定 ---
    void SetRotationOffset(const Vector3& rot) { rotationOffset_ = rot; }
    const Vector3& GetRotationOffset() const { return rotationOffset_; }

    void SetParallaxScale(const Vector2& scale) { parallaxScale_ = scale; }
    const Vector2& GetParallaxScale() const { return parallaxScale_; }

    void SetBaseFov(float fov) { baseFov_ = fov; }
    float GetBaseFov() const { return baseFov_; }

    void SetEnableParallax(bool enable) { enableParallax_ = enable; }
    bool IsParallaxEnabled() const { return enableParallax_; }

#ifdef USE_IMGUI
    /// <summary>
    /// ImGui上にスカイボックスの色・回転・視差パラメータの調整UIを描画する
    /// </summary>
    void DrawImGui();
#endif // USE_IMGUI

private:
    // キューブマップテクスチャのハンドル
    uint32_t textureHandle_ = 0;

    // --- 見渡し・視差・画角設定 ---
    // 追加の基準回転オフセット（ラジアン）
    Vector3 rotationOffset_ = { 0.0f, 0.0f, 0.0f };
    // 2Dカメラ移動時の視差回転スケール（rad / ワールド単位）
    Vector2 parallaxScale_ = { 0.015f, 0.015f };
    // 2Dズーム計算の基準垂直視野角（ラジアン）
    float baseFov_ = 0.45f;
    // 2Dモード時にカメラ移動へ連動して天球を回転させるか
    bool enableParallax_ = false;

    // --- GPUバッファリソース ---
    // 箱メッシュの頂点バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexBuffer_;
    // 箱メッシュのインデックスバッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> indexBuffer_;
    // WVP・World行列用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> transformBuffer_;
    // マテリアル用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> materialBuffer_;

    // --- バッファビュー ---
    // 頂点バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vbView_{};
    // インデックスバッファビュー
    D3D12_INDEX_BUFFER_VIEW ibView_{};

    /// <summary>
    /// シェーダーに送る座標変換定数バッファ構造体
    /// </summary>
    struct TransformationMatrix {
        // ワールド・ビュー・射影合成行列
        Matrix4x4 WVP;
        // ワールド変換行列
        Matrix4x4 World;
    };
    /// <summary>
    /// シェーダーに送るマテリアル定数バッファ構造体
    /// </summary>
    struct Material {
        // 乗算カラー（RGBA 0.0〜1.0）
        Vector4 color;
    };

    // 座標変換バッファへのマップ済みポインタ
    TransformationMatrix *mappedTransform_ = nullptr;
    // マテリアルバッファへのマップ済みポインタ
    Material *mappedMaterial_ = nullptr;

    // インデックス描画に使用する総インデックス数
    uint32_t indexCount_ = 0;
};