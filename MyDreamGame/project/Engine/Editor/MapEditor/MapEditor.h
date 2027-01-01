#pragma once
#ifdef USE_IMGUI
#include <d3d12.h>
#include <memory>
#include <functional>
#include "MapEditorContext.h"
#include "MapEditorCanvas.h"
#include "MapEditorPalette.h"
#include "MapEditorSettings.h"
#include "MapEditorInspector.h"

class SceneManager;
class Camera;

/// <summary>
/// 2Dマップチップおよびルームの編集UI・入力・履歴管理を統括するマップエディタクラス
/// </summary>
class MapEditor {
public:
    MapEditor();
    ~MapEditor() = default;

    /// <summary>
    /// コンテキスト内の利用可能なモデルおよびテクスチャ一覧をスキャンして初期化する
    /// </summary>
    void Initialize();

    // --- UI描画 ---

    /// <summary>
    /// マップチップ編集キャンバスウィンドウを描画し、クリック・ドラッグ等の編集操作を処理する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <param name="activeCamera">アクティブカメラポインタへの参照（非所有、nullptr可）</param>
    /// <param name="renderTextureSrvHandle">プレビュー描画結果のSRVハンドル</param>
    /// <param name="onTabActive">キャンバスタブがフォーカスされたときに呼ばれるコールバック</param>
    void DrawCanvas(
        SceneManager* sceneManager,
        Camera** activeCamera,
        D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle,
        const std::function<void()>& onTabActive = nullptr
    );

    /// <summary>
    /// マップ全体の設定およびステージファイル読み書きUIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <param name="showMapSettings">設定ウィンドウの開閉フラグ</param>
    /// <param name="onSaveSceneConfig">シーン設定保存時に呼ばれるコールバック</param>
    /// <param name="onSelectionCleared">ツール選択解除時に呼ばれるコールバック</param>
    void DrawSettingsUI(
        SceneManager* sceneManager,
        bool& showMapSettings,
        const std::function<void()>& onSaveSceneConfig = nullptr,
        const std::function<void()>& onSelectionCleared = nullptr
    );

    /// <summary>
    /// 選択中ブロックのカスタム設定インスペクターUIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <returns>インスペクターの描画を行った場合はtrue</returns>
    bool DrawInspectorUI(SceneManager* sceneManager);

    // --- 状態アクセサ ---
    bool IsVisible() const { return isVisible_; }
    void SetVisible(bool visible) { isVisible_ = visible; }
    bool& GetVisibleRef() { return isVisible_; }

    bool IsHovered() const { return isHovered_; }
    bool IsRoomDragging() const { return context_ ? context_->GetDraggingRoomIndex() != -1 : false; }

    const char* GetStageFilename() const { return context_ ? context_->GetStageFilename() : ""; }
    void SetStageFilename(const std::string& filename) { if (context_) context_->SetStageFilename(filename); }

    /// <summary>
    /// マップデータ内の開始・ゴール位置から物理A*の探索座標を更新する
    /// </summary>
    void UpdateAStarPositionsFromMap(MapChip2D* mapChip, SceneManager* sceneManager = nullptr) {
        if (context_) context_->UpdateAStarPositionsFromMap(mapChip, sceneManager);
    }
    float GetAStarStartX() const { return context_ ? context_->GetAStarStartX() : 0.0f; }
    float GetAStarStartY() const { return context_ ? context_->GetAStarStartY() : 0.0f; }
    float GetAStarGoalX() const { return context_ ? context_->GetAStarGoalX() : 30.0f; }
    float GetAStarGoalY() const { return context_ ? context_->GetAStarGoalY() : 0.0f; }

    /// <summary>
    /// Undo/Redo履歴をすべて破棄する
    /// </summary>
    void ClearHistory() { if (context_) context_->ClearHistory(); }

    /// <summary>
    /// マップ編集前のスナップショットを取得する
    /// </summary>
    void BeginMapHistoryCapture(MapChip2D* mapChip) { if (context_) context_->BeginMapHistoryCapture(mapChip); }

    /// <summary>
    /// マップ編集後の差分をUndoコマンドとして登録する
    /// </summary>
    void EndMapHistoryCapture(MapChip2D* mapChip) { if (context_) context_->EndMapHistoryCapture(mapChip); }

    /// <summary>
    /// ルーム編集前のスナップショットを取得する
    /// </summary>
    void BeginRoomHistoryCapture(MapChip2D* mapChip) { if (context_) context_->BeginRoomHistoryCapture(mapChip); }

    /// <summary>
    /// ルーム編集後の差分をUndoコマンドとして登録する
    /// </summary>
    void EndRoomHistoryCapture(MapChip2D* mapChip) { if (context_) context_->EndRoomHistoryCapture(mapChip); }

    // --- サブコンポーネントアクセサ ---
    MapEditorContext* GetContext() { return context_.get(); }
    MapEditorCanvas* GetCanvas() { return canvas_.get(); }
    MapEditorPalette* GetPalette() { return palette_.get(); }
    MapEditorSettings* GetSettings() { return settings_.get(); }
    MapEditorInspector* GetInspector() { return inspector_.get(); }

private:
    // マップエディタウィンドウの表示状態
    bool isVisible_ = false;
    // マウスカーソルがマップキャンバス上にあるかどうか
    bool isHovered_ = false;

    // 編集モード・ツール・履歴を保持するコンテキスト
    std::unique_ptr<MapEditorContext> context_;
    // 2Dキャンバス描画とマウス操作を担うビュー
    std::unique_ptr<MapEditorCanvas> canvas_;
    // ブロックツールパレットUI
    std::unique_ptr<MapEditorPalette> palette_;
    // マップサイズ・ファイル読み書き等の設定UI
    std::unique_ptr<MapEditorSettings> settings_;
    // 選択中ブロックの詳細プロパティ編集UI
    std::unique_ptr<MapEditorInspector> inspector_;
};
#endif // USE_IMGUI
