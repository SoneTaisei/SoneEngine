#pragma once
#include "Core/Utility/Structs.h"
#include "Core/Utility/UtilityFunctions.h"
#include "Resource/Model/Model.h"
#include "Core/Utility/BlendMode.h"
#include <deque>

class AnimatorComponent;
class Renderer;

/// <summary>
/// 3Dモデル・マテリアル・座標変換・残像(Trail)描画データを保持する3Dオブジェクトクラス
/// </summary>
class Object3D {
public:
    /// <summary>
    /// モデルとGPU用定数バッファ・残像用リソースを初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    /// <param name="model">描画に使用する共有モデル（非所有）</param>
    void Initialize(ID3D12Device *device, Model *model);

    /// <summary>
    /// マテリアル定数・WVP行列・法線行列を更新し、残像履歴を記録する
    /// </summary>
    void Update();

    /// <summary>
    /// Renderer 経由でこの3Dオブジェクトを描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// ImGui上にTransform・マテリアル・残像設定のデバッグUIを描画する
    /// </summary>
    void DisplayImGui(const std::string &label);

    static void SetEnvironmentMapHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle) {
        sEnvironmentMapHandle = handle;
    }
    static D3D12_GPU_DESCRIPTOR_HANDLE GetEnvironmentMapHandle() {
        return sEnvironmentMapHandle;
    }

    // --- Transformのゲッター ---
    const Vector3 &GetTranslation() const { return transform_.translate; }
    const Vector3 &GetRotation() const { return transform_.rotate; }
    const Vector3 &GetScale() const { return transform_.scale; }
    const EulerTransform &GetTransform() const { return transform_; }

    // --- Transformのセッター ---
    void SetTranslation(const Vector3 &translate) { transform_.translate = translate; }
    void SetRotation(const Vector3 &rotate) { transform_.rotate = rotate; }
    void SetScale(const Vector3 &scale) { transform_.scale = scale; }
    
    void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle) {
        overrideTextureHandle_ = handle;
    }
    const D3D12_GPU_DESCRIPTOR_HANDLE GetTextureHandle() const {
        return overrideTextureHandle_;
    }

    const Material &GetMaterial() const { return material_; }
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

    // --- 名前関連 ---
    const std::string &GetName() const { return name_; }
    void SetName(const std::string &name) { name_ = name; }
    void SetBlendMode(BlendMode blendMode) { blendMode_ = blendMode; }
    void SetIsDoubleSided(bool isDoubleSided) { isDoubleSided_ = isDoubleSided; }
    void SetAnimator(AnimatorComponent* animator) { animator_ = animator; }
    const AnimatorComponent *GetAnimator() const { return animator_; }

    // --- 描画・Renderer用公開Getter ---
    const Model *GetModel() const { return model_; }
    const Material *GetMappedMaterial() const { return mappedMaterial_; }
    const TransformMatrix *GetMappedTransform() const { return mappedTransform_; }
    ID3D12Resource *GetTransformResource() const { return transformResource_.Get(); }
    ID3D12Resource *GetMaterialResource() const { return materialResource_.Get(); }
    const BlendMode GetBlendMode() const { return blendMode_; }
    bool IsDoubleSided() const { return isDoubleSided_; }
    bool IsShowTrail() const { return showTrail_; }
    const std::deque<EulerTransform> &GetTrailHistory() const { return trailHistory_; }
    const int GetTrailLength() const { return trailLength_; }
    const int GetTrailStep() const { return trailStep_; }
    const BlendMode GetTrailBlendMode() const { return trailBlendMode_; }
    static int GetMaxTrails() { return kMaxTrails; }
    const uint8_t *GetMappedTrailTransform() const { return mappedTrailTransform_; }
    const uint8_t *GetMappedTrailMaterial() const { return mappedTrailMaterial_; }
    bool IsTrailFadeOut() const { return trailFadeOut_; }
    const float GetTrailStartAlpha() const { return trailStartAlpha_; }
    ID3D12Resource *GetTrailTransformResource() const { return trailTransformResource_.Get(); }
    ID3D12Resource *GetTrailMaterialResource() const { return trailMaterialResource_.Get(); }

    /// <summary>
    /// 最後に Update() で計算したワールド行列を返す（Renderer::DrawObject3D と同じSRT構成）
    /// </summary>
    const Matrix4x4 &GetWorldMatrix() const { return worldMatrix_; }

    /// <summary>
    /// ジョイント名からワールド座標を取得する
    /// </summary>
    /// <returns>該当ジョイントのワールド座標（スケルトン無し、または名前が見つからない場合は std::nullopt）</returns>
    std::optional<Vector3> GetJointWorldPosition(const std::string &jointName)const;

private:
    // ヒエラルキー表示用のオブジェクト名
    std::string name_ = "GameObject";
    // 描画時のブレンドモード
    BlendMode blendMode_ = BlendMode::kBlendModeNormal;
    // 両面描画（カリング無効）フラグ
    bool isDoubleSided_ = false;
    // マテリアル用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    // マテリアル定数バッファへのマップ済みポインタ
    Material *mappedMaterial_ = nullptr;

    // 平行光源用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> lightResource_;
    // 平行光源バッファへのマップ済みポインタ
    DirectionalLight *mappedLight_ = nullptr;

    // 座標変換用定数バッファ（World, WVP, WorldInverseTranspose）
    Microsoft::WRL::ComPtr<ID3D12Resource> transformResource_;
    // 座標変換バッファへのマップ済みポインタ
    TransformMatrix *mappedTransform_ = nullptr;

    // ポイントライト用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> pointLightResource_;
    // ポイントライトバッファへのマップ済みポインタ
    PointLight *mappedPointLight_ = nullptr;

    // 描画に使用する共有モデル（非所有、未設定時はnullptr）
    Model *model_ = nullptr;
    // スキニングアニメーション用コンポーネント（非所有、未設定時はnullptr）
    AnimatorComponent* animator_ = nullptr;

    // ローカル座標変換（scale, rotate[rad], translate）
    EulerTransform transform_;
    // Update() で計算したワールドSRT行列（ジョイント座標計算用）
    Matrix4x4 worldMatrix_ = TransformFunctions::MakeIdentity4x4();
    // CPU側で編集・保持するマテリアル設定
    Material material_;
    // CPU側で保持する平行光源設定
    DirectionalLight light_;
    // CPU側で保持するポイントライト設定
    PointLight pointLight_;

    // 全Object3Dで共有する環境マップSRVのGPUハンドル
    static D3D12_GPU_DESCRIPTOR_HANDLE sEnvironmentMapHandle;

    // 上書きテクスチャ用リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> textureResource_;
    // 上書きテクスチャ用SRVインデックス
    uint32_t textureSrvHandle_ = 0;
    // モデルの既定テクスチャを上書きするSRVのGPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE overrideTextureHandle_{};

    // 個別環境マップSRVのGPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE environmentMapSrvHandle_{};

    // 参照中のモデルデータ（非所有、未設定時はnullptr）
    ModelData *modelData_ = nullptr;

    // --- 残像 (Trail) 設定 ---
    // 残像描画を有効にするか
    bool showTrail_ = false;
    // 残像を何フレーム間隔でサンプリングするか（フレーム数）
    int trailStep_ = 5;
    // 残像として遡る最大履歴数（フレーム数）
    int trailLength_ = 600;
    // 過去の残像ほどアルファを減衰させるか
    bool trailFadeOut_ = true;
    // 残像描画時のブレンドモード
    BlendMode trailBlendMode_ = BlendMode::kBlendModeAdd;
    // 先頭残像の開始アルファ値（0.0〜1.0）
    float trailStartAlpha_ = 0.5f;

    // 毎フレーム記録する過去Transform履歴（先頭が最新）
    std::deque<EulerTransform> trailHistory_;
    // 履歴バッファに保持する最大フレーム数
    static const int kMaxHistory = 10000;

    // 同時にGPU転送・描画できる残像の最大数
    static const int kMaxTrails = 1024;
    // 残像用の座標変換定数バッファ配列リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> trailTransformResource_;
    // 残像用のマテリアル定数バッファ配列リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> trailMaterialResource_;
    // 残像座標変換バッファへのマップ済み先頭ポインタ
    uint8_t* mappedTrailTransform_ = nullptr;
    // 残像マテリアルバッファへのマップ済み先頭ポインタ
    uint8_t* mappedTrailMaterial_ = nullptr;
};
