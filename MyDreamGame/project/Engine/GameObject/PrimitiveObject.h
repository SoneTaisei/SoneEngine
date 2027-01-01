#pragma once
#include "Core/Utility/Structs.h"
#include "Core/Utility/UtilityFunctions.h"
#include "Resource/Primitive/Primitive.h"
#include "Core/Utility/BlendMode.h"

class Renderer;

/// <summary>
/// プリミティブ形状（板ポリ・立方体など）の描画・親子関係・ビルボード・ゴースト残像を管理するオブジェクトクラス
/// </summary>
class PrimitiveObject {
public:
    /// <summary>
    /// プリミティブ形状と定数バッファ・ゴースト残像用リソースを初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    /// <param name="primitive">描画する共有プリミティブ形状（非所有）</param>
    void Initialize(ID3D12Device* device, Primitive* primitive);

    /// <summary>
    /// ビルボード・親子関係・行列上書きを反映してワールド行列とWVP定数を更新する
    /// </summary>
    void Update();

    /// <summary>
    /// Renderer 経由でこのプリミティブオブジェクトを描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// ImGui上にTransform・マテリアル・残像設定のデバッグUIを描画する
    /// </summary>
    void DisplayImGui(const std::string& label);

    const Vector3& GetTranslation() const { return transform_.translate; }
    void SetTranslation(const Vector3& translate) { transform_.translate = translate; }
    const Vector3& GetRotation() const { return transform_.rotate; }
    void SetRotation(const Vector3& rotate) { transform_.rotate = rotate; }
    const Vector3& GetScale() const { return transform_.scale; }
    void SetScale(const Vector3& scale) { transform_.scale = scale; }

    /// <summary>
    /// SRT計算の代わりに外部ワールド行列を直接使用する設定を切り替える
    /// </summary>
    void SetOverrideMatrix(bool enable, const Matrix4x4& matrix = {}) { 
        overrideMatrix_ = enable; 
        overriddenWorldMatrix_ = matrix; 
    }

    void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle) { textureHandle_ = handle; }
    static void SetDefaultTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle) { sDefaultTextureHandle_ = handle; }
    const Material& GetMaterial() const { return material_; }
    void SetMaterial(const Material& material) { material_ = material; }
    void SetColor(const Vector4& color) { material_.color = color; }
    const Vector4& GetColor() const { return material_.color; }
    void SetLightingType(int32_t type) { material_.lightingType = type; }
    void SetDissolveThreshold(float threshold) { material_.dissolveThreshold = threshold; }
    void SetAlpha(float alpha) { material_.color.w = alpha; }
    void SetEnableEnvironmentMap(int32_t enable) { material_.enableEnvironmentMap = enable; }
    void SetEnableBoxMapping(float enable) { material_.enableBoxMapping = enable; }
    void SetUVTransform(const Matrix4x4 &uvTransform) { material_.uvTransform = uvTransform; }
    void SetAlphaReference(float alphaRef) { material_.alphaReference = alphaRef; }
    void SetShininess(float shininess) { material_.shininess = shininess; }

    // --- 親子関係 ---
    void SetParent(PrimitiveObject* parent) { parent_ = parent; }
    const Matrix4x4& GetWorldMatrix() const { return worldMatrix_; }

    void SetIsBillboard(bool isBillboard) { isBillboard_ = isBillboard; }
    void SetIsDoubleSided(bool isDoubleSided) { isDoubleSided_ = isDoubleSided; }
    void SetBlendMode(BlendMode blendMode) { blendMode_ = blendMode; }
    const BlendMode GetBlendMode() const { return blendMode_; }

    // --- 名前関連 ---
    const std::string &GetName() const { return name_; }
    void SetName(const std::string &name) { name_ = name; }

    // --- 描画・Renderer用公開Getter ---
    const Material *GetMappedMaterial() const { return mappedMaterial_; }
    const TransformMatrix *GetMappedTransform() const { return mappedTransform_; }
    ID3D12Resource *GetTransformResource() const { return transformResource_.Get(); }
    ID3D12Resource *GetMaterialResource() const { return materialResource_.Get(); }
    void SetWorldMatrix(const Matrix4x4 &worldMatrix) { worldMatrix_ = worldMatrix; }
    const Primitive *GetPrimitive() const { return primitive_; }
    const PrimitiveObject *GetParent() const { return parent_; }
    bool IsBillboard() const { return isBillboard_; }
    bool IsDoubleSided() const { return isDoubleSided_; }
    const D3D12_GPU_DESCRIPTOR_HANDLE GetTextureHandle() const { return textureHandle_; }
    static D3D12_GPU_DESCRIPTOR_HANDLE GetDefaultTextureHandle() { return sDefaultTextureHandle_; }
    static int GetMaxGhosts() { return kMaxGhosts; }
    const int GetCurrentGhostIndex() const { return currentGhostIndex_; }
    void IncrementGhostIndex() { currentGhostIndex_++; }
    const uint8_t *GetMappedGhostTransform() const { return mappedGhostTransform_; }
    const uint8_t *GetMappedGhostMaterial() const { return mappedGhostMaterial_; }
    ID3D12Resource *GetGhostTransformResource() const { return ghostTransformResource_.Get(); }
    ID3D12Resource *GetGhostMaterialResource() const { return ghostMaterialResource_.Get(); }

private:
    // オブジェクト識別名
    std::string name_ = "PrimitiveObject";
    // 描画に使用する共有プリミティブ形状（非所有、未初期化時はnullptr）
    Primitive* primitive_ = nullptr;

    // マテリアル用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    // マテリアル定数バッファへのマップ済みポインタ
    Material* mappedMaterial_ = nullptr;

    // 座標変換用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> transformResource_;
    // 座標変換定数バッファへのマップ済みポインタ
    TransformMatrix* mappedTransform_ = nullptr;

    // ローカル座標変換（scale, rotate[rad], translate）
    EulerTransform transform_;
    // CPU側で編集・保持するマテリアル設定
    Material material_;
    // Update() で算出されたワールド行列
    Matrix4x4 worldMatrix_;

    // 親プリミティブオブジェクト（非所有、ルート時はnullptr）
    PrimitiveObject* parent_ = nullptr;
    // カメラ方向へのビルボード回転有効フラグ
    bool isBillboard_ = false;
    // 両面描画（カリング無効）フラグ
    bool isDoubleSided_ = false;
    // 描画時のブレンドモード
    BlendMode blendMode_ = BlendMode::kBlendModeNormal;

    // 使用テクスチャSRVのGPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};
    // テクスチャ未指定時に使用するデフォルトSRVのGPUハンドル
    static D3D12_GPU_DESCRIPTOR_HANDLE sDefaultTextureHandle_;

    // ワールド行列を外部指定値で上書きするか
    bool overrideMatrix_ = false;
    // overrideMatrix_ 有効時に使用するワールド行列
    Matrix4x4 overriddenWorldMatrix_ = {};

    // --- 残像 (Trail) 設定 ---
    // 残像描画の有効フラグ
    bool showTrail_ = false;

    // --- 外部からの残像(ゴースト)描画用 ---
    // 1フレーム内に描画できるゴーストの最大数
    static const int kMaxGhosts = 10000;
    // ゴースト描画用の座標変換定数バッファ配列リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> ghostTransformResource_;
    // ゴースト描画用のマテリアル定数バッファ配列リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> ghostMaterialResource_;
    // ゴースト座標変換バッファへのマップ済み先頭ポインタ
    uint8_t* mappedGhostTransform_ = nullptr;
    // ゴーストマテリアルバッファへのマップ済み先頭ポインタ
    uint8_t* mappedGhostMaterial_ = nullptr;
    // 今フレームで確保済みのゴーストスロット番号
    int currentGhostIndex_ = 0;

public:
    const bool GetShowTrail() const { return showTrail_; }
    void SetShowTrail(bool show) { showTrail_ = show; }

    const  EulerTransform &GetTransform() const { return transform_; }

    /// <summary>
    /// フレーム開始時にゴースト描画用スロットカウンタを0にリセットする
    /// </summary>
    void ResetGhostIndex() { currentGhostIndex_ = 0; }

    /// <summary>
    /// 指定されたTransformとMaterialでゴースト残像を1体描画する
    /// </summary>
    void DrawGhost(const EulerTransform& transform, const Material& material);
};
