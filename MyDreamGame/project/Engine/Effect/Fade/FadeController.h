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

    /// <summary>
    /// 内部レンダラーを生成して初期化する
    /// </summary>
    /// <param name="dxCommon">DirectX管理クラスへのポインタ（非所有）</param>
    void Initialize(DirectXCommon* dxCommon);

    /// <summary>
    /// 進行中のフェードを停止し、描画リソースを解放する
    /// </summary>
    void Finalize();

    /// <summary>
    /// 毎フレーム更新（unscaledDt と scaledDt を受け取る）
    /// </summary>
    /// <param name="unscaledDt">TimeScaleの影響を受けない経過時間（秒）</param>
    /// <param name="scaledDt">TimeScaleを乗算した経過時間（秒）</param>
    void Update(float unscaledDt, float scaledDt);

    /// <summary>
    /// フェードの描画（DirectXCommon::PreDraw2D〜PostDraw2D内で呼ぶ）
    /// </summary>
    void Draw();

    // --- フェード再生API ---
    /// <summary>
    /// プリセット名を指定してフェードアウト〜暗転維持〜フェードインを再生する
    /// </summary>
    /// <param name="presetName">プリセット名（見つからない場合はデフォルト黒フェードを使用）</param>
    /// <param name="onMidpoint">暗転完了時（フェードアウト終了時）に1度だけ呼ばれるコールバック</param>
    /// <param name="overrideCenter">中心UV座標(0〜1)の上書き指定</param>
    void Play(
        const std::string& presetName,
        std::function<void()> onMidpoint = nullptr,
        std::optional<std::array<float, 2>> overrideCenter = std::nullopt);

    /// <summary>
    /// タグからプリセットを選択してフェードを再生する
    /// </summary>
    void PlayByTag(
        const std::string& tag,
        FadePickMode pickMode = FadePickMode::Sequential,
        std::function<void()> onMidpoint = nullptr,
        std::optional<std::array<float, 2>> overrideCenter = std::nullopt);

    /// <summary>
    /// プリセット構造体を直接指定してフェードを再生する
    /// </summary>
    void PlayPreset(
        const FadePreset& preset,
        std::function<void()> onMidpoint = nullptr,
        std::optional<std::array<float, 2>> overrideCenter = std::nullopt);

    /// <summary>
    /// すでに暗転した状態（progress = 1.0）からフェードインを開始する
    /// </summary>
    void StartFadeIn(const std::string& presetName = "");

    /// <summary>
    /// タグ指定でプリセットを選び、暗転状態からフェードインを開始する
    /// </summary>
    void StartFadeInByTag(const std::string& tag, FadePickMode pickMode = FadePickMode::First);

    /// <summary>
    /// "Scene"タグのプリセットに対し、フェードイン所要時間（秒）を上書きしてフェードインを開始する
    /// </summary>
    void StartFadeInWithDuration(float duration);

    /// <summary>
    /// 進行中のフェードを強制停止して透明に戻す
    /// </summary>
    void Stop();

    // --- エディタープレビュー用API ---
    /// <summary>
    /// エディタ上で指定プリセットを最初からプレビュー再生する
    /// </summary>
    void PlayPreview(const FadePreset& preset);

    /// <summary>
    /// エディタ上の手動スクラブプレビュー（progress: 0.0〜1.0）を設定する
    /// </summary>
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

    // フルスクリーンフェード描画レンダラー
    std::unique_ptr<FadeRenderer> renderer_;

    // 再生中のプリセット設定
    FadePreset activePreset_{};
    // 現在のフェード再生ステート
    FadePlayState playState_ = FadePlayState::None;
    // 現フェーズ内の経過時間（秒）
    float timer_ = 0.0f;
    // シェーダーへ渡す正規化進行度（0.0: 透明 〜 1.0: 完全暗転）
    float progress_ = 0.0f;
    // 現フェーズ内の正規化経過時間（0.0 〜 1.0）
    float normalizedPhaseTime_ = 0.0f;
    // フェードアウト完了時に実行するコールバック
    std::function<void()> onMidpointCallback_;
    // 中間コールバック呼び出し済みフラグ
    bool midpointInvoked_ = false;

    // 手動スクラブプレビューの有効フラグ
    bool manualPreviewEnabled_ = false;
    // 手動プレビュー時に描画するプリセット設定
    FadePreset manualPreviewPreset_{};
    // 手動プレビューの進行度（0.0 〜 1.0）
    float manualPreviewProgress_ = 0.0f;
};
