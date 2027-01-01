#pragma once
#ifdef USE_IMGUI
#include <string>
#include <vector>

class SceneManager;
class AnimationEditorContext;

/// <summary>
/// アニメーションエディターのドープシート（タイムライン）UIを描画・操作するクラス
/// </summary>
class AnimationDopeSheet {
public:
    AnimationDopeSheet();
    ~AnimationDopeSheet() = default;

    /// <summary>
    /// タイムライン状態を初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// ドープシート（タイムライン）のImGuiウィンドウを描画する
    /// </summary>
    /// <param name="sceneManager">現在のシーンを取得するためのシーンマネージャ（非所有）</param>
    /// <param name="context">アニメーション編集状態を保持するコンテキスト（非所有）</param>
    void DrawDopeSheetUI(SceneManager* sceneManager, AnimationEditorContext* context);

    float& GetTimelineZoom() { return animTimelineZoom_; }
    float GetTimelineZoom() const { return animTimelineZoom_; }

    float& GetTimelineScrollX() { return animTimelineScrollX_; }
    float GetTimelineScrollX() const { return animTimelineScrollX_; }

private:
    // 単一ボーンのキーフレームをドラッグ移動中かどうかのフラグ
    bool isDraggingAnimKeyframe_ = false;
    // ドラッグ中のキーフレームが属するボーン名
    std::string dragAnimKeyJointName_;
    // ドラッグ開始時のキーフレーム時刻（秒）
    float dragAnimKeyStartTime_ = 0.0f;
    // ドラッグ中の現在のキーフレーム時刻（秒）
    float dragAnimKeyCurrentTime_ = 0.0f;

    // サマリー行（全ボーン一括）のキーフレームをドラッグ移動中かどうかのフラグ
    bool isSummaryKeyDrag_ = false;
    // サマリードラッグ開始時の時刻（秒）
    float dragSummaryStartTime_ = 0.0f;
    // サマリードラッグ中の現在時刻（秒）
    float dragSummaryCurrentTime_ = 0.0f;

    /// <summary>
    /// サマリードラッグ時に同時移動する各ボーンのチャンネル別キーインデックス群
    /// </summary>
    struct DragChannelKeys {
        // 対象のボーン（ノード）名
        std::string nodeName;
        // 回転キーフレームのインデックス一覧
        std::vector<size_t> rotateIndices;
        // 移動キーフレームのインデックス一覧
        std::vector<size_t> translateIndices;
        // 拡縮キーフレームのインデックス一覧
        std::vector<size_t> scaleIndices;
    };
    // ドラッグ移動対象となっているボーン別キー情報リスト
    std::vector<DragChannelKeys> dragTargetKeys_;

    // ルーラー上でシーク位置をドラッグ操作中かどうかのフラグ
    bool isAnimRulerScrubbing_ = false;
    // タイムラインの横ズーム倍率（1秒あたりのピクセル幅、px/s）
    float animTimelineZoom_ = 200.0f;
    // タイムラインの横スクロールオフセット（px）
    float animTimelineScrollX_ = 0.0f;
};
#endif // USE_IMGUI
