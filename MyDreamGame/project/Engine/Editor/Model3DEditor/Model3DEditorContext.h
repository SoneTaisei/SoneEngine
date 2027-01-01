#pragma once
#include <vector>
#include <memory>
#include <string>
#include <d3d12.h>
#include "PlacedObject3D.h"
#include "GameObject/PrimitiveObject.h"
#include "Core/Utility/Vector2.h"
#include "Core/Utility/Vector3.h"

/// <summary>
/// 3Dモデル配置データ・ギズモ設定・Undo履歴・レベルファイルI/Oを管理する共有コンテキストクラス
/// </summary>
class Model3DEditorContext {
public:
    /// <summary>
    /// ビューポート上のトランスフォームギズモ操作モード
    /// </summary>
    enum class GizmoMode {
        Translation = 0, // 平行移動
        Rotation = 1,    // 回転
        Scale = 2        // スケール
    };

    /// <summary>
    /// ギズモ操作時の座標基準空間
    /// </summary>
    enum class GizmoSpace {
        World = 0, // ワールド座標軸
        Local = 1  // オブジェクトのローカル座標軸
    };

    Model3DEditorContext();
    ~Model3DEditorContext();

    /// <summary>
    /// 配置モデルデータを保持するシングルトンインスタンスを取得する（エディタ非搭載ビルドとも共有）
    /// </summary>
    static Model3DEditorContext* GetInstance();

    /// <summary>
    /// シングルトンインスタンスを破棄する
    /// </summary>
    static void DestroyInstance();

    /// <summary>
    /// D3D12デバイスを保持し、グリッド床生成・レベルファイルスキャン・既定ファイル読込を行う
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有、nullptr可）</param>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// ステータスメッセージタイマー・グリッド床位置・全配置オブジェクトを更新する
    /// </summary>
    void Update();

    /// <summary>
    /// グリッド床（有効時）および全配置3Dオブジェクトを描画する
    /// </summary>
    /// <param name="drawGridFloor">3Dグリッド床を描画する場合はtrue</param>
    void Draw(bool drawGridFloor = false);

    // --- オブジェクト管理 ---

    /// <summary>
    /// 指定モデルで配置オブジェクトを新規作成してシーンに追加する
    /// </summary>
    /// <param name="name">オブジェクト識別名</param>
    /// <param name="modelDir">モデルディレクトリの相対パス</param>
    /// <param name="modelFileName">モデルファイル名</param>
    /// <param name="position">配置する初期ワールド座標</param>
    /// <returns>追加されたオブジェクトへの非所有ポインタ（生成失敗時はnullptr）</returns>
    PlacedObject3D* AddObject(const std::string& name, const std::string& modelDir, const std::string& modelFileName, const Vector3& position);

    /// <summary>
    /// 指定した配置オブジェクトをリストから削除する
    /// </summary>
    /// <param name="target">削除対象のオブジェクト（非所有、nullptr時は何もしない）</param>
    void RemoveObject(PlacedObject3D* target);

    /// <summary>
    /// 指定した配置オブジェクトを複製してリストへ追加する
    /// </summary>
    /// <param name="target">複製元のオブジェクト（非所有、nullptr時はnullptrを返す）</param>
    /// <returns>複製された新しいオブジェクトへの非所有ポインタ</returns>
    PlacedObject3D* DuplicateObject(PlacedObject3D* target);

    /// <summary>
    /// 現在選択中のオブジェクト情報をクリップボードへコピーする
    /// </summary>
    void CopySelectedObject();

    /// <summary>
    /// クリップボード内のオブジェクト情報を新規オブジェクトとして貼り付ける
    /// </summary>
    /// <returns>貼り付けられたオブジェクトへの非所有ポインタ（クリップボードが空の場合はnullptr）</returns>
    PlacedObject3D* PasteObject();
    bool HasClipboard() const { return hasClipboard_; }

    /// <summary>
    /// 配置済みオブジェクトと選択状態をすべてクリアする
    /// </summary>
    void ClearObjects();

    const std::vector<std::unique_ptr<PlacedObject3D>>& GetObjects() const { return objects_; }
    std::vector<std::unique_ptr<PlacedObject3D>>& GetObjects() { return objects_; }

    PlacedObject3D* GetSelectedObject() const { return selectedObject_; }
    void SetSelectedObject(PlacedObject3D* obj) { selectedObject_ = obj; }
    void ClearSelection() { selectedObject_ = nullptr; }

    // --- ギズモ設定 ---
    GizmoMode GetGizmoMode() const { return gizmoMode_; }
    void SetGizmoMode(GizmoMode mode) { gizmoMode_ = mode; }

    GizmoSpace GetGizmoSpace() const { return gizmoSpace_; }
    void SetGizmoSpace(GizmoSpace space) { gizmoSpace_ = space; }

    bool IsSnapEnabled() const { return snapEnabled_; }
    void SetSnapEnabled(bool enabled) { snapEnabled_ = enabled; }
    float GetTranslateSnap() const { return translateSnap_; }
    float GetRotateSnapDeg() const { return rotateSnapDeg_; }
    float GetScaleSnap() const { return scaleSnap_; }

    // --- 保存と読み込み ---

    /// <summary>
    /// 現在の配置オブジェクト一覧をJSONファイルへ保存する
    /// </summary>
    /// <param name="filePath">保存先パス（空文字時は現在のファイルパスを使用）</param>
    /// <returns>保存に成功した場合はtrue</returns>
    bool SaveToFile(const std::string& filePath = "");

    /// <summary>
    /// JSONファイルから配置オブジェクト一覧を読み込む
    /// </summary>
    /// <param name="filePath">読み込み元パス（空文字時は現在のファイルパスを使用）</param>
    /// <returns>読み込みに成功した場合はtrue</returns>
    bool LoadFromFile(const std::string& filePath = "");

    /// <summary>
    /// 指定されたレベルデータJSONファイルを削除する
    /// </summary>
    /// <param name="filePath">削除対象のパス（空文字時は現在のファイルパスを使用）</param>
    /// <returns>削除に成功した場合はtrue</returns>
    bool DeleteFile(const std::string& filePath = "");

    /// <summary>
    /// シーンに紐づくレベルデータJSONを読み込む（ファイルが存在しない場合は配置を空にする）
    /// </summary>
    void LoadLevelData(const std::string& filePath);

    /// <summary>
    /// ステージ名やマップパスに連動してレベルデータJSONを切り替える
    /// </summary>
    void LoadForStage(const std::string& stagePathOrName);

    /// <summary>
    /// 配置をすべて空にし、Undo/Redo履歴をクリアして新規シーン状態にする
    /// </summary>
    void NewScene();

    /// <summary>
    /// LevelDataディレクトリ配下のレベルJSONファイル一覧を再スキャンする
    /// </summary>
    void ScanLevelFiles();

    const std::vector<std::string>& GetAvailableLevelFiles() const { return availableLevelFiles_; }
    const std::string& GetCurrentFilePath() const { return currentFilePath_; }
    void SetCurrentFilePath(const std::string& path);
    std::string GetCurrentFileName() const;
    std::string GetCurrentBaseName() const;
    static std::string StripJsonExtension(const std::string& filename);

    /// <summary>
    /// ファイル名またはパスをLevelData基準のフルパスへ解決する
    /// </summary>
    std::string ResolveFilePath(const std::string& fileNameOrPath) const;

    // --- ステータスメッセージ通知 ---
    const std::string& GetStatusMessage() const { return statusMessage_; }
    float GetStatusMessageTimer() const { return statusMessageTimer_; }
    void SetStatusMessage(const std::string& msg, float duration = 3.0f) {
        statusMessage_ = msg;
        statusMessageTimer_ = duration;
    }

    // --- Undo / Redo ---

    /// <summary>
    /// Undo/Redo用の単一配置オブジェクト状態スナップショット
    /// </summary>
    struct PlacedObjectSnapshot {
        // オブジェクトの一意ID
        uint64_t id = 0;
        // オブジェクト表示名
        std::string name;
        // モデルディレクトリの相対パス
        std::string modelDirectory;
        // モデルファイル名
        std::string modelFileName;
        // ワールド座標
        Vector3 translation{ 0.0f, 0.0f, 0.0f };
        // オイラー角回転（ラジアン）
        Vector3 rotation{ 0.0f, 0.0f, 0.0f };
        // スケール倍率
        Vector3 scale{ 1.0f, 1.0f, 1.0f };
        // 乗算カラー（RGBA）
        Vector4 color{ 1.0f, 1.0f, 1.0f, 1.0f };
        // 両面描画を有効にするかどうか
        bool doubleSided = false;
        // 上書きテクスチャパス（未設定時は空文字）
        std::string texturePath = "";
        // UV平行移動オフセット
        Vector2 uvTranslation{ 0.0f, 0.0f };
        // UVスケール倍率
        Vector2 uvScale{ 1.0f, 1.0f };
        // UV回転角（ラジアン）
        float uvRotation = 0.0f;
        // UVスケール・回転の基準ピボット（UV空間）
        Vector2 uvPivot{ 0.5f, 0.5f };
    };

    /// <summary>
    /// シーン内の全配置オブジェクトと選択IDをまとめたUndo/Redo用スナップショット
    /// </summary>
    struct Model3DEditorSnapshot {
        // 配置オブジェクトごとのスナップショット配列
        std::vector<PlacedObjectSnapshot> objects;
        // 選択中オブジェクトのID（未選択時は0）
        uint64_t selectedId = 0;
    };

    /// <summary>
    /// 現在の全配置オブジェクトと選択状態からスナップショットを生成する
    /// </summary>
    Model3DEditorSnapshot CreateSnapshot() const;

    /// <summary>
    /// スナップショットから全配置オブジェクトと選択状態を復元する
    /// </summary>
    void RestoreSnapshot(const Model3DEditorSnapshot& snapshot);

    /// <summary>
    /// 現在のシーン状態をUndoスタックへ積み、Redoスタックをクリアする
    /// </summary>
    void PushUndoState();

    /// <summary>
    /// 指定済みスナップショットをUndoスタックへ積み、Redoスタックをクリアする
    /// </summary>
    void PushSnapshotToUndo(const Model3DEditorSnapshot& snapshot);

    /// <summary>
    /// 直前の操作を取り消してシーン状態を復元する
    /// </summary>
    void Undo();

    /// <summary>
    /// 取り消した操作をやり直してシーン状態を復元する
    /// </summary>
    void Redo();
    bool CanUndo() const { return !undoStack_.empty(); }
    bool CanRedo() const { return !redoStack_.empty(); }
    void ClearUndoRedo() { undoStack_.clear(); redoStack_.clear(); }

    ID3D12Device* GetDevice() const { return device_; }

    // --- ピッキング補助 ---

    /// <summary>
    /// ワールド空間のレイと全配置オブジェクトの交差判定を行い、最も手前のオブジェクトを返す
    /// </summary>
    /// <param name="rayOrigin">レイの始点（ワールド座標）</param>
    /// <param name="rayDir">レイの方向ベクトル（ワールド空間）</param>
    /// <param name="outDist">ヒットした交差点までのレイパラメータ距離の出力先</param>
    /// <returns>最も手前でヒットしたオブジェクト（ヒットなし時はnullptr）</returns>
    PlacedObject3D* PickObject(const Vector3& rayOrigin, const Vector3& rayDir, float& outDist);

private:
    // オブジェクト初期化に使用するD3D12デバイス（非所有、未初期化時はnullptr）
    ID3D12Device* device_ = nullptr;
    // シーンに配置されている全3Dオブジェクトの所有リスト
    std::vector<std::unique_ptr<PlacedObject3D>> objects_;
    // 現在選択中の配置オブジェクト（非所有、未選択時はnullptr）
    PlacedObject3D* selectedObject_ = nullptr;

    // 過去状態のUndoスナップショット履歴
    std::vector<Model3DEditorSnapshot> undoStack_;
    // やり直し用のRedoスナップショット履歴
    std::vector<Model3DEditorSnapshot> redoStack_;
    // Update呼び出しごとに加算されるエディタフレームカウンタ
    uint64_t currentFrame_ = 0;
    // 最後にUndoまたはRedoを実行したフレーム番号（同一フレーム多重実行防止用）
    uint64_t lastUndoRedoFrame_ = 0;

    // 現在のギズモ操作モード（移動・回転・拡縮）
    GizmoMode gizmoMode_ = GizmoMode::Translation;
    // 現在のギズモ座標空間（ワールド・ローカル）
    GizmoSpace gizmoSpace_ = GizmoSpace::World;

    // ギズモ操作時のグリッドスナップ有効フラグ
    bool snapEnabled_ = false;
    // 平行移動のスナップ刻み幅（ワールド単位）
    float translateSnap_ = 0.5f;
    // 回転のスナップ刻み角度（度）
    float rotateSnapDeg_ = 15.0f;
    // スケールのスナップ刻み幅
    float scaleSnap_ = 0.25f;

    // 現在読み書きしているレベルデータJSONのパス
    std::string currentFilePath_ = "resources/json/shared/LevelData/placed_models.json";
    // LevelDataディレクトリ内で検出されたJSONファイルパス一覧
    std::vector<std::string> availableLevelFiles_;
    // UI表示用のステータスメッセージ
    std::string statusMessage_ = "";
    // ステータスメッセージの残り表示時間（秒）
    float statusMessageTimer_ = 0.0f;

    // コピー＆ペースト用のシリアライズ済みオブジェクトデータ
    nlohmann::json clipboardJson_;
    // クリップボードに有効なデータが入っているかどうか
    bool hasClipboard_ = false;

    // 3D深度テスト付きプロシージャルグリッド床オブジェクト
    std::unique_ptr<class PrimitiveObject> gridFloorObj_;
};
