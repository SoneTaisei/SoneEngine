#pragma once
#ifdef USE_IMGUI
#include <imgui.h>
#include "Editor/Replay/ReplayManager.h"
#include "Editor/Replay/ReplayIO.h"

class EditorCommandManager;
class SceneManager;
class EditorManager;

/// <summary>
/// リプレイエディターのImGuiウィンドウ描画とタイムライン操作状態を管理するクラス
/// </summary>
class EditorReplayUI {
public:
    /// <summary>タイムライン上で選択中のキー入力ブロック</summary>
    struct SelectedReplayBlock {
        int trackIdx = -1;
        int startFrame = -1;
        int endFrame = -1;

        bool IsValid() const {
            return trackIdx >= 0 && trackIdx < 7 && startFrame >= 0 && endFrame > startFrame;
        }
        bool Equals(int t, int s, int e) const {
            return trackIdx == t && startFrame == s && endFrame == e;
        }
        void Clear() {
            trackIdx = -1;
            startFrame = -1;
            endFrame = -1;
        }
    };

    /// <summary>ブロックのドラッグ操作モード</summary>
    enum class ReplayBlockDragMode {
        None,        // 操作なし
        Move,        // ブロック全体の移動
        ResizeLeft,  // 左端ドラッグによる開始フレーム変更
        ResizeRight  // 右端ドラッグによる終了フレーム変更
    };

    EditorReplayUI() = default;
    ~EditorReplayUI() = default;

    /// <summary>タイムラインウィンドウの描画とブロック編集・シーク操作の処理</summary>
    void DrawTimelineWindow(bool* pOpen, EditorManager* editorManager, EditorCommandManager* cmdManager);
    /// <summary>マイメディア（一時履歴・保存済みリプレイ一覧）ウィンドウの描画</summary>
    void DrawHierarchyWindow(bool* pOpen, EditorManager* editorManager);
    /// <summary>リプレイ設定用のインスペクター描画</summary>
    void DrawReplaySettingsInspector(EditorManager* editorManager, EditorCommandManager* cmdManager, SceneManager* sceneManager);

    bool IsHovered() const { return isReplayEditorHovered_; }
    void SetHovered(bool hovered) { isReplayEditorHovered_ = hovered; }

    const SelectedReplayBlock& GetSelectedBlock() const { return selectedReplayBlock_; }
    void ClearSelection() { selectedReplayBlock_.Clear(); }

    float* GetAStarStartPos() { return aStarStartPos_; }
    float* GetAStarGoalPos() { return aStarGoalPos_; }

private:
    bool isReplayEditorHovered_ = false; // タイムライン上にマウスがあるか
    float timelineZoom_ = 4.0f;          // 1フレームあたりの描画幅(px)
    float timelineScrollX_ = 0.0f;

    SelectedReplayBlock selectedReplayBlock_;
    ReplayBlockDragMode replayBlockDragMode_ = ReplayBlockDragMode::None;
    ReplayBlockDragMode pendingBlockDragMode_ = ReplayBlockDragMode::None; // ドラッグ開始しきい値判定待ちのモード
    ImVec2 dragStartMousePos_ = ImVec2(0.0f, 0.0f);
    SelectedReplayBlock draggingBlockOriginal_;
    int dragStartMouseFrame_ = 0;
    bool isRulerScrubbing_ = false; // ルーラー上でシークバーをドラッグ中か

    // Undo/Redo用にドラッグ開始前の状態をスナップショット保持
    ReplayData replayDragOldReplayData_;
    SelectedReplayBlock replayDragOldSelectedBlock_;

    int saveTargetHistoryIdx_ = -1;
    char saveFileNameBuf_[128] = "replay_1";

    float aStarStartPos_[2] = { 0.0f, 0.0f };
    float aStarGoalPos_[2] = { 30.0f, 0.0f };
};
#endif
