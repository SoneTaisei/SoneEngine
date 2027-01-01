#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <cstdint>
#include <Windows.h>
#include <string>
#include <chrono>
#include "Core/Utility/UtilityFunctions.h"
#include "Core/Utility/TransformFunctions.h"

/// <summary>
/// DirectX12デバイス、コマンドリスト、スワップチェーン、各種パイプライン、ポストエフェクト、シャドウマップを統括するクラス
/// </summary>
class DirectXCommon {
public:
    /// <summary>
    /// DirectXCommonのインスタンスを取得する（Initialize時に設定された静的参照を返す、未初期化時はnullptr）
    /// </summary>
    static DirectXCommon *GetInstance();
    
    /// <summary>
    /// 適用するポストエフェクトの種類
    /// </summary>
    enum class PostEffect {
        kNone,                // ポストエフェクトなし（歪み波有効時のみ歪み適用）
        kGrayscale,           // グレースケール
        kSepia,               // セピア調
        kVignette,            // ビネット
        kSmoothing,           // ボックス平滑化ぼかし
        kGaussian,            // ガウスぼかし
        kComposite,           // 複合ポストエフェクト
        kDepthBasedOutline,   // 深度ベースアウトライン
        kCompositeAndOutline, // 複合ポストエフェクト＋深度アウトライン
        kIris,                // アイリス（円形マスク）
    };

    /// <summary>
    /// アイリス（円形ワイプ）ポストエフェクト用定数バッファパラメータ
    /// </summary>
    struct IrisParams {
        // 基準中心座標（UV座標: 0.0〜1.0）
        float center[2] = {0.5f, 0.5f};
        // 円の半径（UV空間基準）
        float radius = 1.0f;
        // 境界のぼかし幅（UV空間基準）
        float smoothness = 0.01f;
        // マスク外側の塗りつぶし色（RGBA）
        float maskColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        // 演出方向（0: Iris Out 閉じる, 1: Iris In 開く）
        int isIrisIn = 0;
        // 画面のアスペクト比（幅 / 高さ）
        float aspectRatio = 16.0f / 9.0f;
        // 16バイトアライメント用パディング
        float padding[2] = {};
    };

    /// <summary>
    /// ビネットポストエフェクト用定数バッファパラメータ
    /// </summary>
    struct VignetteParams {
        // 周辺減光の色（RGBA）
        float color[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        // ビネットの広がり係数
        float scale = 16.0f;
        // ビネットの減衰指数
        float power = 0.8f;
    };

    /// <summary>
    /// ボックススムージング（平滑化）用定数バッファパラメータ
    /// </summary>
    struct SmoothingParams {
        // カーネルの半径（1=3x3, 2=5x5, 3=7x7）
        int kernelSize = 1;
        // 1テクセルのサイズ（1.0 / テクスチャ解像度）
        float texelSize[2] = {};
        // スムージングの強度（0.0=元画像, 1.0=完全適用）
        float strength = 1.0f;
    };

    /// <summary>
    /// ガウスぼかし用定数バッファパラメータ
    /// </summary>
    struct GaussianParams {
        // ガウス分布の標準偏差
        float sigma = 2.0f;
        // 1テクセルのサイズ（1.0 / テクスチャ解像度）
        float texelSize[2] = {};
        // 16バイトアライメント用のパディング
        float padding[1];
    };

    /// <summary>
    /// 複合ポストエフェクト（色調補正・ぼかし・放射ブラー・ディゾルブ・ノイズ・アイリス・レターボックス）用定数バッファパラメータ
    /// </summary>
    struct CompositeParams {
        // グレースケール適用強度（0.0〜1.0）
        float grayscaleStrength = 0.0f;
        // セピア調適用強度（0.0〜1.0）
        float sepiaStrength = 0.0f;
        // ビネットの有効フラグ（0: 無効, 1: 有効）
        int enableVignette = 0;
        // ビネットの広がり係数
        float vignetteScale = 16.0f;

        // ビネットの減衰指数
        float vignettePower = 0.8f;
        // ぼかし種別（0: なし, 1: ボックスぼかし, 2: ガウスぼかし）
        int blurType = 0;
        // ボックスぼかしカーネル半径
        int boxBlurKernelSize = 1;
        // ボックスぼかし適用強度（0.0〜1.0）
        float boxBlurStrength = 1.0f;

        // ビネットの色（RGBA）
        float vignetteColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};

        // ガウスぼかしの標準偏差
        float gaussianSigma = 2.0f;
        // 1テクセルのサイズ（1.0 / テクスチャ解像度）
        float texelSize[2] = {};
        // 16バイトアライメント用パディング
        float padding = 0.0f;

        // --- Radial Blur ---
        // ラジアルブラーの有効フラグ（0: 無効, 1: 有効）
        int enableRadialBlur = 0;
        // ラジアルブラー中心座標（UV: 0.0〜1.0）
        float radialBlurCenter[2] = {0.5f, 0.5f};
        // ブラーの広がり幅
        float radialBlurWidth = 0.0f;
        // サンプリング回数
        int32_t radialBlurSamples = 10;
        // 16バイトアライメント用パディング
        float radialPadding[3] = {};

        // --- Dissolve ---
        // ディゾルブの有効フラグ（0: 無効, 1: 有効）
        int enableDissolve = 0;
        // ディゾルブしきい値（0.0〜1.0）
        float dissolveThreshold = 0.0f;
        // 境界エッジの発光幅
        float dissolveEdgeWidth = 0.03f;
        // dissolveEdgeColorの16バイトアライメント用パディング
        float dissolvePadding = 0.0f;

        // ディゾルブ境界エッジの色（RGB）
        float dissolveEdgeColor[3] = {1.0f, 0.4f, 0.3f};
        // dissolveBgColorの16バイトアライメント用パディング
        float dissolvePadding2 = 0.0f;

        // ディゾルブ透過部の背景色（RGB）
        float dissolveBgColor[3] = {0.0f, 0.0f, 0.0f};
        // 全体サイズ144バイト整合用パディング
        float dissolvePadding3 = 0.0f;

        // --- Noise (32 bytes aligned) ---
        // フィルムグレイン/ノイズの有効フラグ（0: 無効, 1: 有効）
        int enableNoise = 0;
        // ノイズの適用強度
        float noiseStrength = 0.3f;
        // ノイズ合成モード（0: Normal, 1: Add, 2: Multiply, 3: Screen, 4: Overlay）
        int noiseBlendMode = 1;
        // ノイズの細かさスケール
        float noiseScale = 128.0f;

        // ノイズアニメーション用の経過時間（秒）
        float noiseTime = 0.0f;
        // 16バイトアライメント用パディング
        float noisePadding[3] = {};

        // --- Iris (48 bytes aligned) ---
        // コンポジット内アイリスの有効フラグ（0: 無効, 1: 有効）
        int enableIris = 0;
        // アイリス中心座標（UV: 0.0〜1.0）
        float irisCenter[2] = {0.5f, 0.5f};
        // アイリス半径（UV空間基準）
        float irisRadius = 1.0f;

        // アイリス境界のぼかし幅
        float irisSmoothness = 0.01f;
        // アイリス方向（0: Iris Out, 1: Iris In）
        int isIrisIn = 0;
        // 画面のアスペクト比（幅 / 高さ）
        float irisAspectRatio = 16.0f / 9.0f;
        // 16バイトアライメント用パディング
        float irisPadding1 = 0.0f;

        // アイリス外側のマスク色（RGBA）
        float irisMaskColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};

        // --- Letterbox (32 bytes aligned) ---
        // レターボックス（上下黒帯）の有効フラグ（0: 無効, 1: 有効）
        int enableLetterbox = 0;
        // 上下帯それぞれの高さ割合（UV: 0.0〜0.5）
        float letterboxHeight = 0.12f;
        // 帯境界のぼかし幅
        float letterboxSmoothness = 0.002f;
        // 16バイトアライメント用パディング
        float letterboxPadding = 0.0f;

        // レターボックスの色（RGBA）
        float letterboxColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    };

    // 同時に処理可能な画面歪み波（衝撃波）の最大数
    static constexpr int kMaxDistortionWaves = 4;

    /// <summary>
    /// 画面歪み（衝撃波）1波分のパラメータ構造体
    /// </summary>
    struct DistortionWave {
        // 衝撃波の中心座標（UV: 0.0〜1.0）
        float center[2] = {0.5f, 0.5f};
        // 衝撃波の現在半径（UV空間基準）
        float radius = 0.0f;
        // 波紋リングの厚み
        float thickness = 0.08f;

        // 歪みの強度
        float strength = 0.0f;
        // 16バイトアライメント用パディング
        float padding[3] = {};
    };

    /// <summary>
    /// 画面歪みポストエフェクト全体の定数バッファパラメータ
    /// </summary>
    struct DistortionParams {
        // 有効な歪み波の数（0〜kMaxDistortionWaves）
        int activeCount = 0;
        // 画面のアスペクト比（幅 / 高さ）
        float aspectRatio = 16.0f / 9.0f;
        // 16バイトアライメント用パディング
        float padding[2] = {};
        // 歪み波データ配列
        DistortionWave waves[kMaxDistortionWaves]{};
    };
    


	/// <summary>
	/// DirectX12デバイス、スワップチェーン、各種パイプライン、フェンスを初期化する
	/// </summary>
	/// <param name="hwnd">描画対象のウィンドウハンドル</param>
	/// <param name="windowWidth">初期クライアント幅（px）</param>
	/// <param name="windowHeight">初期クライアント高さ（px）</param>
	void Initialize(HWND hwnd,int32_t windowWidth,int32_t windowHeight);

	/// <summary>
	/// GPU同期イベントハンドル等のOSリソースを解放する
	/// </summary>
	void Finalize();

	/// <summary>
	/// メインのRenderTextureをクリアして3D描画開始状態へ遷移させる
	/// </summary>
	void PreDraw();

	/// <summary>
	/// コマンド実行と画面表示（ExecuteCommandsとPresent）を連続して行う
	/// </summary>
	void PostDraw();

    /// <summary>
    /// 現在のバックバッファを表示状態へ遷移し、コマンドリストを閉じてGPUへ提出する
    /// </summary>
    void ExecuteCommands();

    /// <summary>
    /// 画面を表示（Present）し、フェンス同期・FPS固定・次フレーム用コマンドリセットを行う
    /// </summary>
    void Present();

    /// <summary>
    /// ImGuiや最終画面コピーを描く直前に、描画先をスワップチェーンのバックバッファへ切り替える
    /// </summary>
    void PreDrawSwapchain();

    /// <summary>
    /// シャドウパス等の後に描画先をメインのRenderTextureと深度バッファへ復帰する
    /// </summary>
    void RestoreMainRenderTarget();

    /// <summary>
    /// オフスクリーン描画用のRenderTextureとポストプロセス用リソース・SRV/RTVを初期化する
    /// </summary>
    void InitializeRenderTexture();
    
    /// <summary>
    /// RenderTextureに対して選択中のポストエフェクトを実行する（RenderTexture -> PostProcessTexture）
    /// </summary>
    void ExecutePostEffect();

    /// <summary>
    /// ポストエフェクト完了後に最前面2Dスプライトを描画するため、最終出力ターゲットをRENDER_TARGETへ遷移する
    /// </summary>
    void PreDraw2D();

    /// <summary>
    /// 最前面2Dスプライト描画後、最終出力ターゲットをPIXEL_SHADER_RESOURCEへ戻す
    /// </summary>
    void PostDraw2D();

    /// <summary>
    /// ポストプロセス済みテクスチャの内容を現在のスワップチェーン画面へコピー描画する
    /// </summary>
    void DrawRenderTexture();

    /// <summary>
    /// スカイボックス描画用のルートシグネチャとパイプラインステートを生成する
    /// </summary>
	void CreateSkyboxPipeline();

    /// <summary>
    /// シャドウマップ用の深度テクスチャ・DSV/SRV・定数バッファを初期化する
    /// </summary>
    void InitializeShadowMap();

    /// <summary>
    /// 通常/スキニング用シャドウマップ描画パイプラインステートを生成する
    /// </summary>
    void CreateShadowMapPipelines();
    
    /// <summary>
    /// GPU完了待機後にスワップチェーン、深度バッファ、RenderTextureのサイズを変更し直す
    /// </summary>
    /// <param name="width">新しいクライアント幅（px）</param>
    /// <param name="height">新しいクライアント高さ（px）</param>
    void ResizeSwapchain(int32_t width, int32_t height);
    
    // --- ポストエフェクト設定 ---
    void SetPostEffect(PostEffect effect) { postEffect_ = effect; }
    PostEffect GetPostEffect() const { return postEffect_; }
    bool IsPostEffectEnabled() const { return isPostEffectEnabled_; }
    void SetPostEffectEnabled(bool enabled) { isPostEffectEnabled_ = enabled; }
    bool IsDepthBasedOutlineEnabled() const { return isDepthBasedOutlineEnabled_; }
    void SetDepthBasedOutlineEnabled(bool enabled) { isDepthBasedOutlineEnabled_ = enabled; }
    int32_t GetWindowWidth() const { return windowWidth_; }
    int32_t GetWindowHeight() const { return windowHeight_; }

	// --- ゲッター ---
	ID3D12Device *GetDevice() const { return device_.Get(); }
	ID3D12GraphicsCommandList *GetCommandList() const { return commandList_.Get(); }
	DXGI_SWAP_CHAIN_DESC1 GetSwapChainDesc() const { return swapChainDesc_; }
	D3D12_RENDER_TARGET_VIEW_DESC GetRtvDesc() const { return rtvDesc_; }
	ID3D12RootSignature *GetRootSignature() const { return rootSignature_.Get(); }
	ID3D12PipelineState *GetGraphicsPipelineState() const { return graphicsPipelineState_.Get(); }
	ID3D12RootSignature *GetSkinningRootSignature() const { return skinningRootSignature_.Get(); }
	ID3D12PipelineState *GetSkinningPipelineState() const { return skinningPipelineState_.Get(); }
	ID3D12PipelineState *GetGraphicsPipelineStateNoCull() const { return graphicsPipelineStateNoCull_.Get(); }
	ID3D12PipelineState *GetGraphicsPipelineStateAdditive() const { return graphicsPipelineStateAdditive_.Get(); }
	ID3D12PipelineState *GetGraphicsPipelineStateNoCullAdditive() const { return graphicsPipelineStateNoCullAdditive_.Get(); }
	ID3D12PipelineState *GetGraphicsPipelineStateTransparent() const { return graphicsPipelineStateTransparent_.Get(); }
	ID3D12PipelineState *GetSpritePipelineState() const { return spritePipelineState_.Get(); }
    ID3D12CommandQueue *GetCommandQueue() const { return commandQueue_.Get(); }
    IDxcUtils *GetDxcUtils() const { return dxcUtils_.Get(); }
    IDxcCompiler3 *GetDxcCompiler() const { return dxcCompiler_.Get(); }
    IDxcIncludeHandler *GetIncludeHandler() const { return includeHandler_.Get(); }
    ID3D12RootSignature *GetCopyImageRootSignature() const { return copyImageRootSignature_.Get(); }
    ID3D12PipelineState *GetCopyImagePipelineState() const { return copyImagePipelineState_.Get(); }
    ID3D12PipelineState *GetGrayscalePipelineState() const { return grayscalePipelineState_.Get(); }
    ID3D12PipelineState *GetSepiaPipelineState() const { return sepiaPipelineState_.Get(); }
    ID3D12PipelineState *GetVignettePipelineState() const { return vignettePipelineState_.Get(); }
    ID3D12PipelineState *GetSmoothingPipelineState() const { return smoothingPipelineState_.Get(); }
    ID3D12PipelineState *GetGaussianPipelineState() const { return gaussianPipelineState_.Get(); }
    ID3D12PipelineState *GetIrisPipelineState() const { return irisPipelineState_.Get(); }
    ID3D12PipelineState *GetDistortionPipelineState() const { return distortionPipelineState_.Get(); }
    ID3D12RootSignature *GetSkyboxRootSignature() const { return skyboxRootSignature_.Get(); }
    ID3D12PipelineState *GetSkyboxPipelineState() const { return skyboxPipelineState_.Get(); }
    D3D12_GPU_DESCRIPTOR_HANDLE GetRenderTextureSrvHandleGPU() const { return renderTextureSrvHandleGPU_; }
    D3D12_GPU_DESCRIPTOR_HANDLE GetPostProcessSrvHandleGPU() const { return finalPostProcessSRVHandle_.ptr != 0 ? finalPostProcessSRVHandle_ : postProcessSrvHandleGPU_; }
    
    // --- シャドウマップ関連ゲッター ---
    ID3D12Resource* GetShadowMapResource() const { return shadowMapResource_.Get(); }
    D3D12_CPU_DESCRIPTOR_HANDLE GetShadowMapDsvCPUHandle() const { return shadowMapDsvHandleCPU_; }
    D3D12_GPU_DESCRIPTOR_HANDLE GetShadowMapSrvHandleGPU() const { return shadowMapSrvHandleGPU_; }
    ID3D12RootSignature* GetShadowMapRootSignature() const { return shadowMapRootSignature_.Get(); }
    ID3D12PipelineState* GetShadowMapPipelineState() const { return shadowMapPipelineState_.Get(); }
    ID3D12PipelineState* GetShadowMapSkinningPipelineState() const { return shadowMapSkinningPipelineState_.Get(); }
    D3D12_GPU_VIRTUAL_ADDRESS GetShadowGlobalGPUAddress() const { return shadowGlobalParamResource_ ? shadowGlobalParamResource_->GetGPUVirtualAddress() : 0; }
    void SetShadowLightViewProjection(const Matrix4x4& lightVP) {
        if (shadowGlobalParamData_) {
            *shadowGlobalParamData_ = lightVP;
        }
    }
    const D3D12_VIEWPORT& GetViewport() const { return viewport_; }
    const D3D12_RECT& GetScissorRect() const { return scissorRect_; }
    const D3D12_VIEWPORT& GetShadowViewport() const { return shadowViewport_; }
    const D3D12_RECT& GetShadowScissorRect() const { return shadowScissorRect_; }
    VignetteParams* GetVignetteParamsData() { return vignetteParamsData_; }
    SmoothingParams* GetSmoothingParamsData() { return smoothingParamsData_; }
    GaussianParams* GetGaussianParamsData() { return gaussianParamsData_; }
    CompositeParams* GetCompositeParamsData() { return compositeParamsData_; }
    IrisParams* GetIrisParamsData() { return irisParamsData_; }
    DistortionParams* GetDistortionParamsData() { return distortionParamsData_; }

    /// <summary>
    /// 登録中の画面歪み波（衝撃波）をすべて無効化する
    /// </summary>
    void ClearDistortionWaves() {
        if (distortionParamsData_) {
            distortionParamsData_->activeCount = 0;
        }
    }

    void SetVignetteParams(const VignetteParams& params) { if (vignetteParamsData_) *vignetteParamsData_ = params; }
    void SetSmoothingParams(const SmoothingParams& params) { if (smoothingParamsData_) *smoothingParamsData_ = params; }
    void SetGaussianParams(const GaussianParams& params) { if (gaussianParamsData_) *gaussianParamsData_ = params; }
    void SetCompositeParams(const CompositeParams& params) { if (compositeParamsData_) *compositeParamsData_ = params; }
    void SetIrisParams(const IrisParams& params) { if (irisParamsData_) *irisParamsData_ = params; }

    /// <summary>
    /// アイリス中心座標をUV空間（0.0〜1.0）で設定する
    /// </summary>
    void SetIrisCenter(float x, float y) {
        if (irisParamsData_) {
            irisParamsData_->center[0] = x;
            irisParamsData_->center[1] = y;
        }
        if (compositeParamsData_) {
            compositeParamsData_->irisCenter[0] = x;
            compositeParamsData_->irisCenter[1] = y;
        }
    }

    /// <summary>
    /// ワールド座標をビュー射影行列でスクリーンUV座標に変換し、アイリス中心として設定する
    /// </summary>
    void SetIrisCenterFromWorldPos(const Vector3& worldPos, const Matrix4x4& viewProjectionMatrix) {
        Vector3 ndc = TransformFunctions::EulerTransform(worldPos, viewProjectionMatrix);
        float uvX = (ndc.x + 1.0f) * 0.5f;
        float uvY = (1.0f - ndc.y) * 0.5f;
        SetIrisCenter(uvX, uvY);
    }
    void SetIrisRadius(float radius) {
        if (irisParamsData_) {
            irisParamsData_->radius = radius;
        }
        if (compositeParamsData_) {
            compositeParamsData_->irisRadius = radius;
        }
    }
    void SetIrisIn(bool isIrisIn) {
        if (irisParamsData_) {
            irisParamsData_->isIrisIn = isIrisIn ? 1 : 0;
        }
        if (compositeParamsData_) {
            compositeParamsData_->isIrisIn = isIrisIn ? 1 : 0;
        }
    }
    void SetIrisSmoothness(float smoothness) {
        if (irisParamsData_) {
            irisParamsData_->smoothness = smoothness;
        }
        if (compositeParamsData_) {
            compositeParamsData_->irisSmoothness = smoothness;
        }
    }
    void SetIrisMaskColor(float r, float g, float b, float a = 1.0f) {
        if (irisParamsData_) {
            irisParamsData_->maskColor[0] = r;
            irisParamsData_->maskColor[1] = g;
            irisParamsData_->maskColor[2] = b;
            irisParamsData_->maskColor[3] = a;
        }
        if (compositeParamsData_) {
            compositeParamsData_->irisMaskColor[0] = r;
            compositeParamsData_->irisMaskColor[1] = g;
            compositeParamsData_->irisMaskColor[2] = b;
            compositeParamsData_->irisMaskColor[3] = a;
        }
    }
    void SetCompositeIrisEnabled(bool enabled) {
        if (compositeParamsData_) {
            compositeParamsData_->enableIris = enabled ? 1 : 0;
        }
    }

    void SetCompositeLetterboxEnabled(bool enabled) {
        if (compositeParamsData_) {
            compositeParamsData_->enableLetterbox = enabled ? 1 : 0;
        }
    }
    void SetLetterboxHeight(float height) {
        if (compositeParamsData_) {
            compositeParamsData_->letterboxHeight = height;
        }
    }
    void SetLetterboxSmoothness(float smoothness) {
        if (compositeParamsData_) {
            compositeParamsData_->letterboxSmoothness = smoothness;
        }
    }
    void SetLetterboxColor(float r, float g, float b, float a = 1.0f) {
        if (compositeParamsData_) {
            compositeParamsData_->letterboxColor[0] = r;
            compositeParamsData_->letterboxColor[1] = g;
            compositeParamsData_->letterboxColor[2] = b;
            compositeParamsData_->letterboxColor[3] = a;
        }
    }

    void SetDissolveMaskTexture(D3D12_GPU_DESCRIPTOR_HANDLE handle) { dissolveMaskSrvHandleGPU_ = handle; }

    /// <summary>
    /// メッシュ背面押し出しアウトライン用の定数バッファパラメータ
    /// </summary>
    struct OutlineParams {
        // アウトラインの押し出し太さ
        float thickness = 0.015f;
        // 16バイトアライメント用パディング
        float padding[3];
    };

    ID3D12PipelineState *GetGraphicsPipelineStateOutline() const { return graphicsPipelineStateOutline_.Get(); }
    bool IsOutlineEnabled() const {
#ifndef USE_IMGUI
        // リリースビルドのみアウトラインを非表示
        return false;
#else
        return isOutlineEnabled_;
#endif // !USE_IMGUI
    }
    void SetOutlineEnabled(bool enabled) { isOutlineEnabled_ = enabled; }
    float GetOutlineThickness() const { return outlineParamsData_ ? outlineParamsData_->thickness : 0.015f; }
    void SetOutlineThickness(float thickness) {
        if (outlineParamsData_) {
            outlineParamsData_->thickness = thickness;
        }
    }
    D3D12_GPU_VIRTUAL_ADDRESS GetOutlineParamsGPUAddress() const {
        return outlineParamResource_->GetGPUVirtualAddress();
    }

private:
	// DirectXのインスタンス作成
	void CreateDxInstance();
	// スワップチェーンとRTV(描画先)の作成
	void CreateFinalRenderTargets();
	// パイプラインステートオブジェクト(描画ルール)の作成
	void CreatePipelines();
    // ポストエフェクト専用のパイプライン作成関数
	void CreatePostEffectPipelines();
	// FPS固定初期化
	void InitializeFixFPS();
	// FPS固定更新
	void UpdateFixFPS();

private:
	// DirectXCommonインスタンスへの静的参照（非所有、Initializeで設定）
    static DirectXCommon *instance_;

	// 描画対象のウィンドウハンドル（未初期化時はnullptr）
	HWND hwnd_ = nullptr;
	// クライアント領域の幅（px）
	int32_t windowWidth_ = 0;
	// クライアント領域の高さ（px）
	int32_t windowHeight_ = 0;

	// --- DirectX12基盤オブジェクト ---
	// DXGIファクトリ
	Microsoft::WRL::ComPtr<IDXGIFactory7> dxgiFactory_;
	// DirectX12デバイス
	Microsoft::WRL::ComPtr<ID3D12Device> device_;
	// コマンドキュー
	Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
	// コマンドアロケータ
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator_;
	// グラフィックスコマンドリスト
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;
	// スワップチェーン
	Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;
	// スワップチェーンのダブルバッファ用バックバッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> swapChainResources_[2];
	// スワップチェーン/オフスクリーンRTV用ディスクリプタヒープ
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvDescriptorHeap_;
	// スワップチェーン記述子
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc_{};
	// RTV記述子
	D3D12_RENDER_TARGET_VIEW_DESC rtvDesc_{};
	// 標準3D描画用ルートシグネチャ
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	// 標準3D不透明描画パイプラインステート（背面カリングあり）
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_;
    // スキニング3D描画用ルートシグネチャ
    Microsoft::WRL::ComPtr<ID3D12RootSignature> skinningRootSignature_;
    // スキニング3D描画用パイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> skinningPipelineState_;
	// 両面描画用パイプラインステート（カリングなし）
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineStateNoCull_;
	// 加算合成パイプラインステート（背面カリングあり）
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineStateAdditive_;
	// 両面加算合成パイプラインステート（カリングなし）
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineStateNoCullAdditive_;
	// 半透明αブレンド描画パイプラインステート
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineStateTransparent_;
	// 2Dスプライト描画パイプラインステート
	Microsoft::WRL::ComPtr<ID3D12PipelineState> spritePipelineState_;
	// オフスクリーン描画用のビューポート
	D3D12_VIEWPORT viewport_{};
	// オフスクリーン描画用のシザー矩形
	D3D12_RECT scissorRect_{};

    // スワップチェーン描画用のビューポート
	D3D12_VIEWPORT swapchainViewport_{};
	// スワップチェーン描画用のシザー矩形
	D3D12_RECT swapchainScissorRect_{};
	// 深度ステンシルバッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;
	// 深度ステンシルビュー（DSV）用ディスクリプタヒープ
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap_;
    // DXCシェーダーコンパイラ用ユーティリティ
    Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
    // DXCシェーダーコンパイラ本体
    Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;
    // シェーダーの#include解決ハンドラ
    Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;

	// --- RenderTexture・ポストエフェクト関連 ---
    // メインのオフスクリーン描画先RenderTextureリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> renderTextureResource_;
    // RenderTexture用RTVのCPUハンドル
    D3D12_CPU_DESCRIPTOR_HANDLE renderTextureRtvHandle_{};
    // RenderTexture用SRVのCPUハンドル
    D3D12_CPU_DESCRIPTOR_HANDLE renderTextureSrvHandleCPU_{};
    // RenderTexture用SRVのGPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandleGPU_{};

    // ポストプロセス結果の出力先テクスチャリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> postProcessResource_;
    // ポストプロセス出力先用RTVのCPUハンドル
    D3D12_CPU_DESCRIPTOR_HANDLE postProcessRtvHandle_{};
    // ポストプロセス出力先用SRVのCPUハンドル
    D3D12_CPU_DESCRIPTOR_HANDLE postProcessSrvHandleCPU_{};
    // ポストプロセス出力先用SRVのGPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE postProcessSrvHandleGPU_{};
    // 最終的なポストエフェクト出力結果のSRV GPUハンドル（Swapchainコピー元）
    D3D12_GPU_DESCRIPTOR_HANDLE finalPostProcessSRVHandle_{};

	// フルスクリーンコピーおよびポストエフェクト共通ルートシグネチャ
	Microsoft::WRL::ComPtr<ID3D12RootSignature> copyImageRootSignature_;
    // 単純画像コピー用PSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> copyImagePipelineState_;
    // グレースケールPSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> grayscalePipelineState_;
    // セピアPSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> sepiaPipelineState_;
    // ビネットPSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> vignettePipelineState_;
    // スムージングPSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> smoothingPipelineState_;
    // ガウスぼかしPSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> gaussianPipelineState_;
    // 複合ポストエフェクトPSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> compositePipelineState_;
    // アイリスPSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> irisPipelineState_;
    // 画面歪み（衝撃波）PSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> distortionPipelineState_;

    // ビネット用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vignetteParamResource_;
    // マップ済みビネットパラメータへのポインタ（未初期化時はnullptr）
    VignetteParams* vignetteParamsData_ = nullptr;

    // スムージング用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> smoothingParamResource_;
    // マップ済みスムージングパラメータへのポインタ（未初期化時はnullptr）
    SmoothingParams* smoothingParamsData_ = nullptr;

    // ガウスぼかし用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> gaussianParamResource_;
    // マップ済みガウスぼかしパラメータへのポインタ（未初期化時はnullptr）
    GaussianParams* gaussianParamsData_ = nullptr;

    // 複合ポストエフェクト用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> compositeParamResource_;
    // マップ済み複合ポストエフェクトパラメータへのポインタ（未初期化時はnullptr）
    CompositeParams* compositeParamsData_ = nullptr;

    // アイリス用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> irisParamResource_;
    // マップ済みアイリスパラメータへのポインタ（未初期化時はnullptr）
    IrisParams* irisParamsData_ = nullptr;

    // 画面歪み用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> distortionParamResource_;
    // マップ済み画面歪みパラメータへのポインタ（未初期化時はnullptr）
    DistortionParams* distortionParamsData_ = nullptr;

    // ディゾルブエフェクトで使用するマスクテクスチャのSRV GPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE dissolveMaskSrvHandleGPU_{};

    // 現在選択されているポストエフェクト種別
    PostEffect postEffect_ = PostEffect::kComposite;
    // ポストエフェクト全体を有効にするか
    bool isPostEffectEnabled_ = true;
    // 深度ベースアウトラインパスを有効にするか
    bool isDepthBasedOutlineEnabled_ = true;

	// スカイボックス用ルートシグネチャ
	Microsoft::WRL::ComPtr<ID3D12RootSignature> skyboxRootSignature_;
    // スカイボックス用パイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> skyboxPipelineState_;

    // メッシュ背面押し出しアウトライン用パイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineStateOutline_;
    // アウトライン設定用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> outlineParamResource_;
    // マップ済みアウトラインパラメータへのポインタ（未初期化時はnullptr）
    OutlineParams* outlineParamsData_ = nullptr;
    // メッシュアウトライン描画を有効にするか（USE_IMGUI時のみ参照）
    bool isOutlineEnabled_ = false;

    // --- DepthBasedOutline ポストエフェクト関連 ---
    /// <summary>
    /// 深度値からビュー空間座標を復元するための逆射影行列パラメータ
    /// </summary>
    struct ProjectionInverseParams {
        // 射影行列の逆行列
        Matrix4x4 projectionInverse;
    };
    // 深度ベースアウトライン用PSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> depthBasedOutlinePipelineState_;
    // 逆射影行列用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> projectionInverseParamResource_;
    // マップ済み逆射影行列パラメータへのポインタ（未初期化時はnullptr）
    ProjectionInverseParams* projectionInverseParamsData_ = nullptr;
    // 深度テクスチャ読み取り用SRVのCPUハンドル
    D3D12_CPU_DESCRIPTOR_HANDLE depthStencilSrvHandleCPU_{};
    // 深度テクスチャ読み取り用SRVのGPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE depthStencilSrvHandleGPU_{};
	
    // --- シャドウマップ関連 ---
    // シャドウマップの幅（px）
    static constexpr uint32_t kShadowMapWidth = 2048;
    // シャドウマップの高さ（px）
    static constexpr uint32_t kShadowMapHeight = 2048;
    // シャドウマップ用深度リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> shadowMapResource_;
    // シャドウマップ専用DSVヒープ
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> shadowMapDsvHeap_;
    // シャドウマップDSVのCPUハンドル
    D3D12_CPU_DESCRIPTOR_HANDLE shadowMapDsvHandleCPU_{};
    // シャドウマップSRVのCPUハンドル
    D3D12_CPU_DESCRIPTOR_HANDLE shadowMapSrvHandleCPU_{};
    // シャドウマップSRVのGPUハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE shadowMapSrvHandleGPU_{};

    // シャドウマップ描画用ルートシグネチャ
    Microsoft::WRL::ComPtr<ID3D12RootSignature> shadowMapRootSignature_;
    // 通常モデル用シャドウマップ描画PSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> shadowMapPipelineState_;
    // スキニングモデル用シャドウマップ描画PSO
    Microsoft::WRL::ComPtr<ID3D12PipelineState> shadowMapSkinningPipelineState_;

    // ライトビュー射影行列用のシャドウグローバル定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> shadowGlobalParamResource_;
    // マップ済みライトビュー射影行列へのポインタ（未初期化時はnullptr）
    Matrix4x4* shadowGlobalParamData_ = nullptr;
    // シャドウマップ描画用ビューポート
    D3D12_VIEWPORT shadowViewport_{};
    // シャドウマップ描画用シザー矩形
    D3D12_RECT shadowScissorRect_{};
	
	// --- 同期・フレーム制御関連 ---
	// GPU完了待機用フェンス
	Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
	// 現在のフェンス値
	uint64_t fenceValue_ = 0;
	// フェンス完了通知用Win32イベントハンドル
	HANDLE fenceEvent_;

	// スワップチェーン各バックバッファのRTV CPUハンドル
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[2];

	// 現在の描画対象バックバッファインデックス（0または1）
	UINT backBufferIndex_ = 0;

	// FPS固定制御用の前回基準時刻
	std::chrono::steady_clock::time_point reference_;

    // ポストエフェクトの経過時間計測用開始時刻
    std::chrono::steady_clock::time_point startTime_;
};

