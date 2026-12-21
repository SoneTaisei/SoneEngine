#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <array>
#include "FadePreset.h"
#include "FadeRenderer.h"

class DirectXCommon;

/// <summary>
/// フェード進行の現在ステート
/// </summary>
enum class FadePlayState {
    None = 0,
    FadeOut, // 閉じていく（progress: 0 -> 1）
    Hold,    // 暗転維持（progress: 1）
    FadeIn   // 開いていく（progress: 1 -> 0）
};

/// <summary>
/// 画面フェードの進行・コールバック・描画を統合管理するシングルトン
/// </summary>
class FadeController {
public:
    static FadeController* GetInstance();

    FadeController(const FadeController&) = delete;
    FadeController& operator=(const FadeController&) = delete;

    void Initialize(DirectXCommon* dxCommon);
    void Finalize();

    /// <summary>
    /// 毎フレーム更新（unscaledDt と scaledDt を受け取る）
    /// </summary>
    void Update(float unscaledDt, float scaledDt);

    /// <summary>
    /// フェードの描画（DirectXCommon::PreDraw2D〜PostDraw2D内で呼ぶ）
    /// </summary>
    void Draw();

    // --- フェード再生API ---
    void Play(
        const std::string& presetName,
        std::function<void()> onMidpoint = nullptr,
        std::optional<std::array<float, 2>> overrideCenter = std::nullopt);

    void PlayByTag(
        const std::string& tag,
        FadePickMode pickMode = FadePickMode::Sequential,
        std::function<void()> onMidpoint = nullptr,
        std::optional<std::array<float, 2>> overrideCenter = std::nullopt);

    void PlayPreset(
        const FadePreset& preset,
        std::function<void()> onMidpoint = nullptr,
        std::optional<std::array<float, 2>> overrideCenter = std::nullopt);

    /// <summary>
    /// すでに暗転した状態（progress = 1.0）からフェードインを開始する
    /// </summary>
    void StartFadeIn(const std::string& presetName = "");
    void StartFadeInByTag(const std::string& tag, FadePickMode pickMode = FadePickMode::First);
    void StartFadeInWithDuration(float duration);

    /// <summary>
    /// 進行中のフェードを強制停止して透明に戻す
    /// </summary>
    void Stop();

    // --- エディタープレビュー用API ---
    void PlayPreview(const FadePreset& preset);
    void SetManualPreview(bool enabled, const FadePreset& preset, float progress);
    bool IsManualPreview() const { return manualPreviewEnabled_; }

    // --- 状態取得 ---
    FadePlayState GetPlayState() const { return playState_; }
    bool IsFading() const { return playState_ != FadePlayState::None; }
    bool IsFadingOut() const { return playState_ == FadePlayState::FadeOut; }
    bool IsHolding() const { return playState_ == FadePlayState::Hold; }
    bool IsFadingIn() const { return playState_ == FadePlayState::FadeIn; }
    float GetProgress() const { return progress_; }
    float GetNormalizedPhaseTime() const { return normalizedPhaseTime_; }
    const std::string& GetActivePresetName() const { return activePreset_.name; }

private:
    FadeController() = default;
    ~FadeController() = default;

    void InvokeMidpointCallback();
    FadeShaderParams BuildShaderParams(const FadePreset& preset, float progress) const;

    std::unique_ptr<FadeRenderer> renderer_;

    FadePreset activePreset_{};
    FadePlayState playState_ = FadePlayState::None;
    float timer_ = 0.0f;
    float progress_ = 0.0f;
    float normalizedPhaseTime_ = 0.0f;
    std::function<void()> onMidpointCallback_;
    bool midpointInvoked_ = false;

    // エディター手動スクラブプレビュー用
    bool manualPreviewEnabled_ = false;
    FadePreset manualPreviewPreset_{};
    float manualPreviewProgress_ = 0.0f;
};
