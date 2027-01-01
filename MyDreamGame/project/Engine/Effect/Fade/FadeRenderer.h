#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <array>

class DirectXCommon;

/// <summary>
/// Fade.PS.hlsl に送る定数バッファ構造体（16バイトアライメント済み）
/// </summary>
struct FadeShaderParams {
    // フェード本体カラー（RGBA 0.0〜1.0）
    std::array<float, 4> color = { 0.0f, 0.0f, 0.0f, 1.0f };
    // 境界エッジカラー（RGBA 0.0〜1.0）
    std::array<float, 4> edgeColor = { 1.0f, 0.4f, 0.2f, 0.0f };

    // 進行度（0.0: 透明 〜 1.0: 完全暗転）
    float progress = 0.0f;
    // フェード表現種別（FadeType の整数値）
    int fadeType = 0;
    // 境界のぼかし幅（正規化値）
    float smoothness = 0.02f;
    // レンダーターゲットのアスペクト比（幅 / 高さ）
    float aspectRatio = 16.0f / 9.0f;

    // 中心位置（スクリーンUV座標 0.0〜1.0）
    std::array<float, 2> center = { 0.5f, 0.5f };
    // ワイプ角度（度数法）
    float angleDeg = 0.0f;
    // ディゾルブパターン等の分割スケール
    float patternScale = 18.0f;

    // 境界エッジの発光幅（正規化値）
    float edgeWidth = 0.04f;
    // 16バイトアライメント調整用パディング
    float padding[3] = {};
};

/// <summary>
/// フェード用のフルスクリーントライアングル描画を行う専用レンダラー
/// </summary>
class FadeRenderer {
public:
    FadeRenderer() = default;
    ~FadeRenderer() = default;

    /// <summary>
    /// パイプラインステートと定数バッファを生成して初期化する
    /// </summary>
    /// <param name="dxCommon">DirectX管理クラスへのポインタ（非所有）</param>
    void Initialize(DirectXCommon* dxCommon);

    /// <summary>
    /// GPUリソースと参照を解放する
    /// </summary>
    void Finalize();

    /// <summary>
    /// 現在のコマンドリストにフルスクリーンフェード描画を積む（PreDraw2D〜PostDraw2D内で呼ぶ）
    /// </summary>
    void Draw(const FadeShaderParams& params);

    bool IsInitialized() const { return isInitialized_; }

private:
    void CreatePipeline();

    // DirectX管理クラスへの参照（非所有、未初期化時はnullptr）
    DirectXCommon* dxCommon_ = nullptr;
    // 初期化完了フラグ
    bool isInitialized_ = false;

    // フェード描画用ルートシグネチャ
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    // フェード描画用パイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;

    // シェーダーパラメータ用定数バッファ
    Microsoft::WRL::ComPtr<ID3D12Resource> paramResource_;
    // 定数バッファへのマップ済み書き込みポインタ
    FadeShaderParams* paramData_ = nullptr;
};
