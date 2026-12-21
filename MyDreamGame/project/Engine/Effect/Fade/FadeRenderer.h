#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <array>

class DirectXCommon;

/// <summary>
/// Fade.PS.hlsl に送る定数バッファ構造体（16バイトアライメント済み）
/// </summary>
struct FadeShaderParams {
    std::array<float, 4> color = { 0.0f, 0.0f, 0.0f, 1.0f };
    std::array<float, 4> edgeColor = { 1.0f, 0.4f, 0.2f, 0.0f };

    float progress = 0.0f;
    int fadeType = 0;
    float smoothness = 0.02f;
    float aspectRatio = 16.0f / 9.0f;

    std::array<float, 2> center = { 0.5f, 0.5f };
    float angleDeg = 0.0f;
    float patternScale = 18.0f;

    float edgeWidth = 0.04f;
    float padding[3] = {};
};

/// <summary>
/// フェード用のフルスクリーントライアングル描画を行う専用レンダラー
/// </summary>
class FadeRenderer {
public:
    FadeRenderer() = default;
    ~FadeRenderer() = default;

    void Initialize(DirectXCommon* dxCommon);
    void Finalize();

    /// <summary>
    /// 現在のコマンドリストにフルスクリーンフェード描画を積む（PreDraw2D〜PostDraw2D内で呼ぶ）
    /// </summary>
    void Draw(const FadeShaderParams& params);

    bool IsInitialized() const { return isInitialized_; }

private:
    void CreatePipeline();

    DirectXCommon* dxCommon_ = nullptr;
    bool isInitialized_ = false;

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;

    Microsoft::WRL::ComPtr<ID3D12Resource> paramResource_;
    FadeShaderParams* paramData_ = nullptr;
};
