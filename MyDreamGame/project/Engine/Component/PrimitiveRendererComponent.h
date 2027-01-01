#pragma once
#include "IComponent.h"
#include "Resource/Primitive/Primitive.h"
#include "Core/Utility/Structs.h"
#include "Core/Utility/BlendMode.h"
#include "Renderer/ConstantBufferPool.h"
#include <wrl/client.h>

/// <summary>
/// GameObjectにアタッチして基本図形（Primitive）を描画するためのコンポーネント
/// </summary>
class PrimitiveRendererComponent : public IComponent {
public:
    PrimitiveRendererComponent();
    ~PrimitiveRendererComponent() override;

    /// <summary>
    /// 定数バッファを確保し、描画するプリミティブを設定して初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有、残像バッファの遅延確保にも保持する）</param>
    /// <param name="primitive">描画対象の基本図形プリミティブ（非所有、nullptr可）</param>
    void Initialize(ID3D12Device* device, Primitive* primitive);

    // --- IComponent オーバーライド ---
    /// <summary>
    /// 引数なし版の初期化処理
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// アニメーション時間の更新、定数バッファへのマテリアル反映、およびトレイル残像の記録を行う
    /// </summary>
    void Update() override;

    /// <summary>
    /// Rendererの描画キューへ自身を登録する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// ImGui上にマテリアル・シェーダー・トレイル設定UIを表示する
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
    void SetAlpha(float alpha) { material_.color.w = alpha; }
    void SetEnableEnvironmentMap(int32_t enable) { material_.enableEnvironmentMap = enable; }
    void SetEnableBoxMapping(float enable) { material_.enableBoxMapping = enable; }
    void SetUVTransform(const Matrix4x4 &uvTransform) { material_.uvTransform = uvTransform; }
    void SetAlphaReference(float alphaRef) { material_.alphaReference = alphaRef; }
    void SetShininess(float shininess) { material_.shininess = shininess; }
    void SetEnvironmentCoefficient(float coeff) { material_.environmentCoefficient = coeff; }
    void SetBlendMode(BlendMode blendMode) { blendMode_ = blendMode; }
    const BlendMode GetBlendMode() const { return blendMode_; }
    void SetUvTransform(const Matrix4x4 &uvTransform) { material_.uvTransform = uvTransform; }
    
    // --- アニメーション・シェーダータイマー用 ---
    /// <summary>
    /// シェーダー用の経過時間パラメータ（uvTransform.m[3][0]）を直接設定する
    /// </summary>
    /// <param name="time">シェーダーへ渡す時間（秒）</param>
    void SetCustomTime(float time) { material_.uvTransform.m[3][0] = time; }
    void SetEnableAutoTime(bool enable) { enableAutoTime_ = enable; }
    bool IsEnableAutoTime() const { return enableAutoTime_; }
    void SetTimeScale(float scale) { timeScale_ = scale; }
    float GetTimeScale() const { return timeScale_; }

    // --- トレイル描画用 ---
    const bool GetShowTrail() const { return showTrail_; }
    void SetShowTrail(bool show) { showTrail_ = show; }

    /// <summary>
    /// 残像（ゴースト）描画用の外部エントリーポイント
    /// </summary>
    /// <param name="commandList">描画先のコマンドリスト</param>
    /// <param name="transform">描画する残像のトランスフォーム</param>
    /// <param name="material">描画する残像のマテリアル</param>
    void DrawGhost(ID3D12GraphicsCommandList* commandList, const EulerTransform& transform, const Material& material);

private:
    // 現在の姿勢とマテリアルをトレイル用の残像バッファへ記録する
    void UpdateGhost(const EulerTransform& currentTransform);
    // 残像用バッファ（1コンポーネントで数MB）を必要になった時にだけ確保する
    void EnsureGhostResources();

    // 残像用バッファの遅延確保に使用するD3D12デバイス（非所有、未初期化時はnullptr）
    ID3D12Device* device_ = nullptr;

    // 描画対象の基本図形プリミティブ（非所有、未設定時はnullptr）
    Primitive* primitive_ = nullptr;
    // 描画に使用するマテリアルパラメータ
    Material material_;
    // 描画時のアルファブレンドモード
    BlendMode blendMode_ = BlendMode::kBlendModeNormal;
    // 使用テクスチャのGPUディスクリプタハンドル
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

    // --- トレイル（残像）用データ ---
    // 残像（トレイル）を記録・表示するかのフラグ
    bool showTrail_ = false;
    // 保持できる残像の最大数
    static const int kMaxGhosts = 10000;
    // 残像ごとの変換行列を格納するGPUバッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> ghostTransformResource_;
    // 残像ごとのマテリアルを格納するGPUバッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> ghostMaterialResource_;
    // 残像用変換行列バッファのマップ済み先頭ポインタ（未確保時はnullptr）
    uint8_t* mappedGhostTransform_ = nullptr;
    // 残像用マテリアルバッファのマップ済み先頭ポインタ（未確保時はnullptr）
    uint8_t* mappedGhostMaterial_ = nullptr;
    // 次に書き込む残像バッファのインデックス
    int currentGhostIndex_ = 0;

    // カメラの向きに正対するビルボード描画を行うかのフラグ
    bool isBillboard_ = false;
    // 背面カリングを無効化して両面描画を行うかのフラグ
    bool isDoubleSided_ = false;

    // --- アニメーションタイマー ---
    // Updateごとに経過時間を自動加算してシェーダーへ送るかのフラグ
    bool enableAutoTime_ = false;
    // 自動加算する経過時間の倍率
    float timeScale_ = 1.0f;
    // シェーダーへ渡す累計経過時間（秒）
    float elapsedTime_ = 0.0f;

public:
    // --- レンダラ向けGPUリソース・フラグ取得 ---
    void SetIsBillboard(bool b) { isBillboard_ = b; }
    bool IsBillboard() const { return isBillboard_; }
    void SetIsDoubleSided(bool d) { isDoubleSided_ = d; }
    bool IsDoubleSided() const { return isDoubleSided_; }

    const D3D12_GPU_VIRTUAL_ADDRESS GetTransformGPUAddress() const { return transformCB_.gpuAddress; }
    const TransformMatrix* GetMappedTransform() const { return mappedTransform_; }
    const D3D12_GPU_VIRTUAL_ADDRESS GetMaterialGPUAddress() const { return materialCB_.gpuAddress; }
    const D3D12_GPU_DESCRIPTOR_HANDLE GetTextureHandle() const { return textureHandle_; }
    const Primitive* GetPrimitive() const { return primitive_; }

    const int GetCurrentGhostIndex() const { return currentGhostIndex_; }
    const ID3D12Resource* GetGhostTransformResource() const { return ghostTransformResource_.Get(); }
    const ID3D12Resource* GetGhostMaterialResource() const { return ghostMaterialResource_.Get(); }
    const uint8_t* GetMappedGhostTransform() const { return mappedGhostTransform_; }
    const uint8_t* GetMappedGhostMaterial() const { return mappedGhostMaterial_; }
    void IncrementGhostIndex() { currentGhostIndex_++; }
};
