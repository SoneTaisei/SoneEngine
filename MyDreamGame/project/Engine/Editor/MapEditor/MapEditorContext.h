#pragma once
#ifdef USE_IMGUI
#include <string>
#include <vector>
#include <set>
#include <memory>
#include "Game2D/MapChip2D.h"

class SceneManager;

/// <summary>
/// マップエディタ各サブモジュール間で共有する編集モード・選択状態・履歴・アセット一覧を管理するコンテキストクラス
/// </summary>
class MapEditorContext {
public:
    /// <summary>
    /// キャンバス上でのマップ編集ツールモード
    /// </summary>
    enum class MapEditMode {
        Normal,     // 通常のブラシ配置・消去
        Select,     // 矩形範囲選択
        Copy,       // 選択範囲のコピー
        Paste,      // クリップボード内容の貼り付け
        BucketFill  // 隣接同種チップの塗りつぶし
    };

    /// <summary>
    /// Undo/Redo用のマップ全体スナップショット
    /// </summary>
    struct MapState {
        // マップの横幅（タイル数）
        int width = 0;
        // マップの縦幅（タイル数）
        int height = 0;
        // 各タイルIDを保持する2次元配列 [y][x]
        std::vector<std::vector<int>> data;
    };

    /// <summary>
    /// Undo/Redo用のルーム境界情報スナップショット
    /// </summary>
    struct RoomState {
        // ステージに定義されたルーム一覧
        std::vector<StageRoom> rooms;
    };

    /// <summary>
    /// Undo/Redo可能な編集操作を表すコマンド基底インターフェース
    /// </summary>
    class IMapCommand {
    public:
        virtual ~IMapCommand() = default;
        /// <summary>
        /// 操作を取り消して直前の状態へ戻す
        /// </summary>
        virtual void Undo() = 0;
        /// <summary>
        /// 取り消した操作をやり直す
        /// </summary>
        virtual void Redo() = 0;
    };

    MapEditorContext();
    ~MapEditorContext() = default;

    /// <summary>
    /// 利用可能なモデル・テクスチャアセットをスキャンしてコンテキストを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// プロジェクト内の3Dモデルファイル（.obj / .gltf / .glb）を再スキャンする
    /// </summary>
    void ScanAvailableModels();

    /// <summary>
    /// プロジェクト内のテクスチャファイル一覧を再スキャンする
    /// </summary>
    void ScanAvailableTextures();

    // --- 編集モード ---
    MapEditMode GetEditMode() const { return mapEditMode_; }
    void SetEditMode(MapEditMode mode) { mapEditMode_ = mode; }

    // --- ツール選択 ---
    int GetSelectedTool() const { return selectedTool_; }
    void SetSelectedTool(int toolId) { selectedTool_ = toolId; }

    // --- 範囲選択 ---
    int GetSelectStartX() const { return selectStartX_; }
    int GetSelectStartY() const { return selectStartY_; }
    int GetSelectEndX() const { return selectEndX_; }
    int GetSelectEndY() const { return selectEndY_; }
    void SetSelectRect(int startX, int startY, int endX, int endY) {
        selectStartX_ = startX;
        selectStartY_ = startY;
        selectEndX_ = endX;
        selectEndY_ = endY;
    }

    /// <summary>
    /// 矩形範囲選択を解除する
    /// </summary>
    void ClearSelection() {
        selectStartX_ = -1;
        selectStartY_ = -1;
        selectEndX_ = -1;
        selectEndY_ = -1;
    }

    /// <summary>
    /// 有効な矩形範囲が選択されているか判定する
    /// </summary>
    bool HasSelection() const {
        return selectStartX_ != -1 && selectStartY_ != -1 && selectEndX_ != -1 && selectEndY_ != -1;
    }

    // --- クリップボード ---
    const std::vector<std::vector<int>>& GetClipboardData() const { return clipboardMapData_; }
    std::vector<std::vector<int>>& GetClipboardData() { return clipboardMapData_; }
    void SetClipboardData(const std::vector<std::vector<int>>& data) { clipboardMapData_ = data; }

    // --- 範囲ドラッグ状態 ---
    bool IsDraggingSelection() const { return isDraggingSelection_; }
    void SetDraggingSelection(bool dragging) { isDraggingSelection_ = dragging; }
    int GetDragStartGridX() const { return dragStartGridX_; }
    int GetDragStartGridY() const { return dragStartGridY_; }
    void SetDragStartGrid(int x, int y) { dragStartGridX_ = x; dragStartGridY_ = y; }

    // --- ペン描画補間 ---
    int GetPrevGridX() const { return prevGridX_; }
    int GetPrevGridY() const { return prevGridY_; }
    void SetPrevGrid(int x, int y) { prevGridX_ = x; prevGridY_ = y; }
    std::vector<std::pair<int, int>>& GetPendingBlocks() { return pendingBlocks_; }

    // --- ルーム編集 ---
    bool IsRoomEditMode() const { return isRoomEditMode_; }
    void SetRoomEditMode(bool mode) { isRoomEditMode_ = mode; }
    int GetDraggingRoomIndex() const { return draggingRoomIndex_; }
    void SetDraggingRoomIndex(int idx) { draggingRoomIndex_ = idx; }
    int GetRoomDragHandle() const { return roomDragHandle_; }
    void SetRoomDragHandle(int handle) { roomDragHandle_ = handle; }
    float GetRoomDragOffsetX() const { return roomDragOffsetX_; }
    float GetRoomDragOffsetY() const { return roomDragOffsetY_; }
    void SetRoomDragOffset(float x, float y) { roomDragOffsetX_ = x; roomDragOffsetY_ = y; }

    // --- ファイル名・サイズ入力 ---
    const char* GetStageFilename() const { return stageFilename_; }
    char* GetStageFilenameBuffer() { return stageFilename_; }
    void SetStageFilename(const std::string& filename);

    /// <summary>
    /// ステージファイル名からマップデータディレクトリのフルパスを組み立てる
    /// </summary>
    std::string GetFullFilePath(const char* filename) const;

    int GetInputWidth() const { return inputWidth_; }
    int GetInputHeight() const { return inputHeight_; }
    void SetInputSize(int w, int h) { inputWidth_ = w; inputHeight_ = h; }

    // --- フィルター ---
    std::set<std::string>& GetCustomToolFilters() { return customToolFilters_; }
    const std::set<std::string>& GetCustomToolFilters() const { return customToolFilters_; }

    // --- リソースリスト ---
    const std::vector<std::string>& GetAvailableModels() const { return availableModels_; }
    const std::vector<std::string>& GetAvailableTextures() const { return availableTextures_; }

    /// <summary>
    /// 指定モデルファイルと同ディレクトリ等にある関連テクスチャ候補一覧を返す
    /// </summary>
    std::vector<std::string> GetAssociatedTexturesForModel(const std::string& modelPath) const;

    // --- Undo / Redo ---

    /// <summary>
    /// コマンドをUndoスタックへ追加し、Redoスタックをクリアする
    /// </summary>
    void PushCommand(std::shared_ptr<IMapCommand> cmd);

    /// <summary>
    /// 直前のマップまたはルーム編集を取り消す
    /// </summary>
    void Undo();

    /// <summary>
    /// 取り消したマップまたはルーム編集をやり直す
    /// </summary>
    void Redo();

    /// <summary>
    /// Undo/Redoの履歴スタックをすべて消去する
    /// </summary>
    void ClearHistory();

    /// <summary>
    /// マップチップ編集前の状態をスナップショット保存する
    /// </summary>
    void BeginMapHistoryCapture(MapChip2D* mapChip);

    /// <summary>
    /// マップチップ編集後の状態との差分をUndoコマンドとして記録する
    /// </summary>
    void EndMapHistoryCapture(MapChip2D* mapChip);

    /// <summary>
    /// ルーム配置編集前の状態をスナップショット保存する
    /// </summary>
    void BeginRoomHistoryCapture(MapChip2D* mapChip);

    /// <summary>
    /// ルーム配置編集後の状態との差分をUndoコマンドとして記録する
    /// </summary>
    void EndRoomHistoryCapture(MapChip2D* mapChip);

    // --- 物理A* 座標自動更新 ---

    /// <summary>
    /// マップ上の開始位置・ゴールチップを検出し、物理A*用の探索座標を更新する
    /// </summary>
    void UpdateAStarPositionsFromMap(MapChip2D* mapChip, SceneManager* sceneManager = nullptr);
    float GetAStarStartX() const { return aStarStartPos_[0]; }
    float GetAStarStartY() const { return aStarStartPos_[1]; }
    float GetAStarGoalX() const { return aStarGoalPos_[0]; }
    float GetAStarGoalY() const { return aStarGoalPos_[1]; }
    void SetAStarStartPos(float x, float y) { aStarStartPos_[0] = x; aStarStartPos_[1] = y; }
    void SetAStarGoalPos(float x, float y) { aStarGoalPos_[0] = x; aStarGoalPos_[1] = y; }

    // --- グリッド線表示設定 ---
    bool IsShowGrid() const { return showGrid_; }
    void SetShowGrid(bool show) { showGrid_ = show; }

private:
    // キャンバス上にグリッド線を描画するかどうか
    bool showGrid_ = true;
    // 現在のマップ編集モード
    MapEditMode mapEditMode_ = MapEditMode::Normal;
    // 選択中の配置ツールID（0 = 消しゴム、100以上 = カスタムブロック）
    int selectedTool_ = 100;

    // --- 範囲選択 ---
    // 矩形選択の開始グリッドX座標（未選択時は-1）
    int selectStartX_ = -1;
    // 矩形選択の開始グリッドY座標（未選択時は-1）
    int selectStartY_ = -1;
    // 矩形選択の終了グリッドX座標（未選択時は-1）
    int selectEndX_ = -1;
    // 矩形選択の終了グリッドY座標（未選択時は-1）
    int selectEndY_ = -1;
    // コピーしたタイルID群を保持するクリップボード [y][x]
    std::vector<std::vector<int>> clipboardMapData_;

    // --- 範囲ドラッグ ---
    // 矩形選択をドラッグ中かどうか
    bool isDraggingSelection_ = false;
    // 範囲ドラッグ開始時のグリッドX座標（未開始時は-1）
    int dragStartGridX_ = -1;
    // 範囲ドラッグ開始時のグリッドY座標（未開始時は-1）
    int dragStartGridY_ = -1;

    // --- Normalモード補間用 ---
    // 連続ドラッグ補間用の前回グリッドX座標（未記録時は-1）
    int prevGridX_ = -1;
    // 連続ドラッグ補間用の前回グリッドY座標（未記録時は-1）
    int prevGridY_ = -1;
    // ストローク中に変更されたタイル座標の蓄積リスト
    std::vector<std::pair<int, int>> pendingBlocks_;

    // --- ルーム編集 ---
    // ルーム境界編集モードが有効かどうか
    bool isRoomEditMode_ = false;
    // ドラッグ中のルームインデックス（未ドラッグ時は-1）
    int draggingRoomIndex_ = -1;
    // ドラッグ中のルームハンドル種別（0:なし, 1:移動, 2〜5:四隅, 6〜9:上下左右辺）
    int roomDragHandle_ = 0;
    // ルーム移動ドラッグ開始時のX方向オフセット（ワールド単位）
    float roomDragOffsetX_ = 0.0f;
    // ルーム移動ドラッグ開始時のY方向オフセット（ワールド単位）
    float roomDragOffsetY_ = 0.0f;

    // --- ファイルとサイズ ---
    // 読み書き対象のステージファイル名バッファ
    char stageFilename_[128] = "map_data.txt";
    // 設定UI上のリサイズ幅入力値（未同期時は-1）
    int inputWidth_ = -1;
    // 設定UI上のリサイズ高さ入力値（未同期時は-1）
    int inputHeight_ = -1;

    // --- フィルター ---
    // パレット表示で有効化されているカスタムブロック種別フィルター集合
    std::set<std::string> customToolFilters_;

    // --- リソース一覧 ---
    // スキャンされた利用可能3Dモデルパス一覧（resourcesからの相対パス）
    std::vector<std::string> availableModels_;
    // スキャンされた利用可能テクスチャパス一覧（resourcesからの相対パス）
    std::vector<std::string> availableTextures_;

    // --- 履歴管理 ---
    // 編集開始時に取得したマップ状態スナップショット
    MapState oldMapState_;
    // 編集開始時に取得したルーム状態スナップショット
    RoomState oldRoomState_;
    // Undoコマンドスタック
    std::vector<std::shared_ptr<IMapCommand>> undoStack_;
    // Redoコマンドスタック
    std::vector<std::shared_ptr<IMapCommand>> redoStack_;

    // --- A*座標 ---
    // 物理A*探索のスタート座標 [x, y]（ワールド単位）
    float aStarStartPos_[2] = { 0.0f, 0.0f };
    // 物理A*探索のゴール座標 [x, y]（ワールド単位）
    float aStarGoalPos_[2] = { 30.0f, 0.0f };
};
#endif // USE_IMGUI
