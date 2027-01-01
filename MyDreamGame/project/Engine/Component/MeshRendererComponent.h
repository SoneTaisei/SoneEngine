#pragma once
#include "IComponent.h"
#include "Resource/Model/Model.h"
#include "Core/Utility/Structs.h"
#include "Core/Utility/BlendMode.h"
#include "Renderer/ConstantBufferPool.h"
#include <wrl/client.h>
#include <string>

/// <summary>
/// GameObjectにアタッチして3Dモデル（Model）を描画するためのコンポーネント
/// </summary>
class MeshRendererComponent : public IComponent {
public:
    MeshRendererComponent();
    ~MeshRendererComponent() override;

    /// <summary>
    /// 定数バッファを確保し、描画する3Dモデルを設定して初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    /// <param name="model">描画対象の3Dモデル（非所有、nullptr可）</param>
    void Initialize(ID3D12Device* device, Model* model);

    // --- IComponent オーバーライド ---
    /// <summary>
    /// 引数なし版の初期化処理
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// 現在のマテリアル設定をGPUの定数バッファへ書き込む
    /// </summary>
    void Update() override;

    /// <summary>
    /// Rendererの描画キューへ自身を登録する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// ImGui上にマテリアル設定UIを表示する
    /// </summary>
    void DisplayImGui() override;

    // --- マテリアル・描画設定 ---

    void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle) { textureHandle_ = handle; }
    const Material& GetMaterial() const { return material_; }
    void SetMaterial(const Material& material) { material_ = material; }
    void SetColor(const Vector4& color) { material_.color = color; }
    const Vector4& GetColor() const { return material_.color; }
    void SetLightingType(int32_t type) { material_.lightingType = type; }
    void SetDissolveThreshold(float threshold) { material_.dissolveThreshold = threshold; }
    void SetBlendMode(BlendMode blendMode) { blendMode_ = blendMode; }
    void SetAlpha(float alpha) { material_.color.w = alpha; }
    void SetEnableEnvironmentMap(int32_t enable) { material_.enableEnvironmentMap = enable; }
    void SetEnableBoxMapping(float enable) { material_.enableBoxMapping = enable; }
    void SetUVTransform(const Matrix4x4 &uvTransform) { material_.uvTransform = uvTransform; }
    void SetAlphaReference(float alphaRef) { material_.alphaReference = alphaRef; }
    void SetShininess(float shininess) { material_.shininess = shininess; }
    void SetEnvironmentCoefficient(float coeff) { material_.environmentCoefficient = coeff; }
    BlendMode GetBlendMode() const { return blendMode_; }
    void SetUvTransform(const Matrix4x4 &uvTransform) { material_.uvTransform = uvTransform; }

    Model* GetModel() const { return model_; }
    void SetModel(Model* model) { model_ = model; }

    // --- モデル・シリアライズ情報 ---
    void SetModelInfo(const std::string& directoryPath, const std::string& fileName) {
        modelDirectory_ = directoryPath;
        modelFileName_ = fileName;
    }
    const std::string& GetModelDirectory() const { return modelDirectory_; }
    const std::string& GetModelFileName() const { return modelFileName_; }
    void SetTexturePath(const std::string& path) { texturePath_ = path; }
    const std::string& GetTexturePath() const { return texturePath_; }

private:
    // 描画対象の3Dモデル（非所有、未設定時はnullptr）
    Model* model_ = nullptr;
    // シリアライズ用のモデル配置ディレクトリパス
    std::string modelDirectory_;
    // シリアライズ用のモデルファイル名
    std::string modelFileName_;
    // シリアライズ用の差し替えテクスチャパス
    std::string texturePath_;
    // 描画に使用するマテリアルパラメータ
    Material material_;
    // 描画時のアルファブレンドモード
    BlendMode blendMode_ = BlendMode::kBlendModeNormal;
    // 差し替えテクスチャのGPUディスクリプタハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};

    // 定数バッファは ConstantBufferPool から切り出して使う
    // （ブロック 1 個ごとにバッファを作ると、マップを開くたびの生成回数が跳ね上がるため）
    ConstantBufferPool::Allocation materialCB_;
    // マテリアル用定数バッファのCPU書き込み先ポインタ（未初期化時はnullptr）
    Material* mappedMaterial_ = nullptr;

    // ConstantBufferPoolから割り当てた変換行列用定数バッファ領域
    ConstantBufferPool::Allocation transformCB_;
    // 変換行列用定数バッファのCPU書き込み先ポインタ（未初期化時はnullptr）
    TransformMatrix* mappedTransform_ = nullptr;

    // 背面カリングを無効化して両面描画を行うかのフラグ
    bool isDoubleSided_ = false;

public:
    // --- レンダラ向けGPUリソース取得・両面設定 ---
    void SetIsDoubleSided(bool d) { isDoubleSided_ = d; }
    bool IsDoubleSided() const { return isDoubleSided_; }
    
    D3D12_GPU_VIRTUAL_ADDRESS GetTransformGPUAddress() const { return transformCB_.gpuAddress; }
    TransformMatrix* GetMappedTransform() const { return mappedTransform_; }
    D3D12_GPU_VIRTUAL_ADDRESS GetMaterialGPUAddress() const { return materialCB_.gpuAddress; }
    Material* GetMappedMaterial() const { return mappedMaterial_; }
    D3D12_GPU_DESCRIPTOR_HANDLE GetTextureHandle() const { return textureHandle_; }
};
