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
    /// <summary>
    /// タイムライン上で選択中のキー入力ブロックを表す構造体
    /// </summary>
    struct SelectedReplayBlock {
        // 対象トラックインデックス（0〜6、未選択時は-1）
        int trackIdx = -1;
        // ブロックの開始フレーム（0以上、未選択時は-1）
        int startFrame = -1;
        // ブロックの終了フレーム（排他的上限、startFrame <= f < endFrame）
        int endFrame = -1;

        /// <summary>
        /// 選択ブロックが有効な範囲を指しているか判定する
        /// </summary>
        bool IsValid() const {
            return trackIdx >= 0 && trackIdx < 7 && startFrame >= 0 && endFrame > startFrame;
        }

        /// <summary>
        /// 指定したトラック・フレーム範囲と一致するか判定する
        /// </summary>
        bool Equals(int t, int s, int e) const {
            return trackIdx == t && startFrame == s && endFrame == e;
        }

        /// <summary>
        /// 選択状態をリセットする
        /// </summary>
        void Clear() {
            trackIdx = -1;
            startFrame = -1;
            endFrame = -1;
        }
    };

    /// <summary>
    /// タイムラインブロックのドラッグ操作モード
    /// </summary>
    enum class ReplayBlockDragMode {
        None,        // 操作なし
        Move,        // ブロック全体の移動
        ResizeLeft,  // 左端ドラッグによる開始フレーム変更
        ResizeRight  // 右端ドラッグによる終了フレーム変更
    };

    EditorReplayUI() = default;
    ~EditorReplayUI() = default;

    /// <summary>
    /// タイムラインウィンドウの描画とブロック編集・シーク操作を処理する
    /// </summary>
    /// <param name="pOpen">ウィンドウ表示状態フラグへのポインタ（非所有）</param>
    /// <param name="editorManager">EditorManagerへのポインタ（非所有）</param>
    /// <param name="cmdManager">Undo/Redoコマンド登録用のマネージャ（非所有）</param>
    void DrawTimelineWindow(bool* pOpen, EditorManager* editorManager, EditorCommandManager* cmdManager);

    /// <summary>
    /// マイメディア（一時履歴・保存済みリプレイ一覧）ウィンドウを描画する
    /// </summary>
    void DrawHierarchyWindow(bool* pOpen, EditorManager* editorManager);

    /// <summary>
    /// リプレイ設定およびAI自動チェック用のインスペクターUIを描画する
    /// </summary>
    void DrawReplaySettingsInspector(EditorManager* editorManager, EditorCommandManager* cmdManager, SceneManager* sceneManager);

    bool IsHovered() const { return isReplayEditorHovered_; }
    void SetHovered(bool hovered) { isReplayEditorHovered_ = hovered; }

    const SelectedReplayBlock& GetSelectedBlock() const { return selectedReplayBlock_; }

    /// <summary>
    /// 選択中のリプレイブロックを解除する
    /// </summary>
    void ClearSelection() { selectedReplayBlock_.Clear(); }

    float* GetAStarStartPos() { return aStarStartPos_; }
    float* GetAStarGoalPos() { return aStarGoalPos_; }

private:
    // タイムライン上にマウスカーソルがあるかどうかのフラグ
    bool isReplayEditorHovered_ = false;
    // タイムラインの横ズーム倍率（1フレームあたりの描画幅、px/frame）
    float timelineZoom_ = 4.0f;
    // タイムラインの横スクロールオフセット（px）
    float timelineScrollX_ = 0.0f;

    // タイムライン上で現在選択中のキー入力ブロック
    SelectedReplayBlock selectedReplayBlock_;
    // 現在実行中のブロックドラッグ操作モード
    ReplayBlockDragMode replayBlockDragMode_ = ReplayBlockDragMode::None;
    // ドラッグ開始しきい値判定待ちの予備操作モード
    ReplayBlockDragMode pendingBlockDragMode_ = ReplayBlockDragMode::None;
    // ドラッグ開始時のマウス座標（スクリーン座標、px）
    ImVec2 dragStartMousePos_ = ImVec2(0.0f, 0.0f);
    // ドラッグ開始時点での元ブロック範囲
    SelectedReplayBlock draggingBlockOriginal_;
    // ドラッグ開始時のマウス位置に対応するフレーム番号
    int dragStartMouseFrame_ = 0;
    // ルーラー上でシークバーをドラッグ操作中かどうかのフラグ
    bool isRulerScrubbing_ = false;

    // Undo/Redo用にドラッグ開始前のリプレイデータを退避するスナップショット
    ReplayData replayDragOldReplayData_;
    // Undo/Redo用にドラッグ開始前の選択ブロック状態を退避するスナップショット
    SelectedReplayBlock replayDragOldSelectedBlock_;

    // ファイル保存ダイアログの対象となっている履歴インデックス（未指定時は-1）
    int saveTargetHistoryIdx_ = -1;
    // リプレイ保存時のファイル名入力バッファ
    char saveFileNameBuf_[128] = "replay_1";

    // 物理ベースA*探索のスタート座標（ワールド座標 X, Y）
    float aStarStartPos_[2] = { 0.0f, 0.0f };
    // 物理ベースA*探索のゴール座標（ワールド座標 X, Y）
    float aStarGoalPos_[2] = { 30.0f, 0.0f };
};
#endif // USE_IMGUI
