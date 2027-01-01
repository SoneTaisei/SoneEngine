#pragma once
#include <string>
#include <vector>
#include "Core/Utility/Structs.h"
#include "GameObject/WorldGif.h"

#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

/// <summary>
/// スプライトシートアニメーションのプレビューおよび2D/3D配置を編集するエディタクラス
/// </summary>
class SpriteAnimationEditor {
public:
    /// <summary>
    /// エディタの編集対象モード
    /// </summary>
    enum class EditorMode {
        World3D, // 3Dワールド配置（板ポリ）モード
        Sprite2D // 2Dスプライト（UI）モード
    };

    SpriteAnimationEditor();
    ~SpriteAnimationEditor() = default;

    /// <summary>
    /// 対象ディレクトリのファイル一覧とステージ一覧を読み込んで初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// プレビュー再生タイマーおよびステータスメッセージ表示時間を更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void Update(float deltaTime);

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiエディタウィンドウと3Dシーン上のギズモを描画する
    /// </summary>
    void DrawUI(bool* pOpen, const ImVec2& gameViewPos = ImVec2(0.0f, 0.0f), const ImVec2& gameViewSize = ImVec2(0.0f, 0.0f));
#endif // USE_IMGUI

    /// <summary>
    /// 対象ディレクトリ内の画像ファイル一覧を再スキャンする
    /// </summary>
    void RefreshFileList();

    /// <summary>
    /// 利用可能なステージ一覧を再取得し、選択状態を同期する
    /// </summary>
    void RefreshStageList();

    /// <summary>
    /// 現在の2Dスプライトアニメーション設定をJSONファイルへ保存する
    /// </summary>
    bool SaveConfigToJson(const std::string& jsonPath);

    /// <summary>
    /// JSONファイルから2Dスプライトアニメーション設定を読み込む
    /// </summary>
    bool LoadConfigFromJson(const std::string& jsonPath);

private:
    std::string GetDefaultJsonPath(const std::string& imagePath) const;
    void ApplyDefaultFrameSize();
    void OnFileSelected(int index);

#ifdef USE_IMGUI
    void DrawWorldPlacementTab(const ImVec2& gameViewPos, const ImVec2& gameViewSize);
    void Draw2DSpriteTab(const ImVec2& gameViewPos, const ImVec2& gameViewSize);
    void DrawTransformGizmo(const ImVec2& vpPos, const ImVec2& vpSize, WorldGifObject* selectedObj);
#endif // USE_IMGUI

private:
    // スプライトシート検索対象ディレクトリ
    const std::string targetDirectory_ = "resources/Sprite/Original/gif";

    // 現在の編集モード
    EditorMode currentMode_ = EditorMode::World3D;

    // 読み込んだ画像ファイルパスのリスト
    std::vector<std::string> fileList_;
    // 選択中のファイルインデックス（未選択時は-1）
    int selectedFileIndex_ = -1;
    // プレビュー用に読み込んだテクスチャハンドル
    uint32_t loadedTextureHandle_ = 0;
    // テクスチャ元画像のサイズ（px）
    Vector2 textureBaseSize_ = { 0.0f, 0.0f };

    // 横方向の分割数
    int columns_ = 4;
    // 縦方向の分割数
    int rows_ = 4;
    // 総フレーム数
    int totalFrames_ = 16;
    // アニメーション再生速度（フレーム/秒）
    float fps_ = 15.0f;
    // ループ再生フラグ
    bool isLoop_ = true;

    // プレビュー再生中フラグ
    bool isPlaying_ = true;
    // 再生経過タイマー（秒）
    float animTimer_ = 0.0f;
    // 現在表示中のフレーム番号
    int currentFrame_ = 0;

    // プレビュー表示倍率
    float previewScale_ = 1.0f;

    // 2Dスプライト配置座標（スクリーン座標 px）
    Vector2 placementPos_ = { 100.0f, 100.0f };
    // 2Dスプライト描画サイズ（px）
    Vector2 placementSize_ = { 64.0f, 64.0f };
    // 2Dスプライト乗算カラー（RGBA 0.0〜1.0）
    Vector4 placementColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    // ゲーム画面オーバーレイ表示フラグ
    bool showInGameOverlay_ = false;

    // 2D用JSON保存・読込パス入力バッファ
    char customJsonPath_[260] = "";
    // ステータス通知メッセージ
    std::string statusMessage_ = "";
    // ステータス通知の残り表示時間（秒）
    float statusTimer_ = 0.0f;
    // コードスニペット表示タブの選択番号
    int codeTabSelection_ = 0;

    // --- 3Dワールド配置（板ポリ）用メンバ ---
    // 配置先ステージ名の一覧
    std::vector<std::string> stageList_;
    // 選択中のステージインデックス
    int selectedStageIndex_ = 0;
    // 選択中の配置済みGIFオブジェクトインデックス（未選択時は-1）
    int selectedPlacedGifIndex_ = -1;

    // 3D移動ギズモの表示フラグ
    bool showTransformGizmo_ = true;
    // ギズモドラッグ中フラグ
    bool isDraggingGizmo_ = false;
    // ドラッグ中のギズモ軸（0: X, 1: Y, 2: Z, 未選択時は-1）
    int gizmoActiveAxis_ = -1;
    // 座標スナップ有効フラグ
    bool isSnapEnabled_ = false;
    // スナップ刻み幅（ワールド単位）
    float snapStep_ = 0.5f;
    // ギズモドラッグ開始時のワールド座標
    Vector3 gizmoDragStartPos_ = { 0.0f, 0.0f, 0.0f };
    // ギズモドラッグ開始時のマウス座標（スクリーン座標 px）
    Vector2 gizmoDragStartMouse_ = { 0.0f, 0.0f };
    // スクリーン空間におけるギズモ軸の単位方向ベクトル
    Vector2 gizmoDragAxisDir2D_ = { 0.0f, 0.0f };
    // スクリーン空間におけるギズモ1ワールド単位あたりの長さ（px）
    float gizmoDragAxisLength2D_ = 1.0f;

    // シーン切り替え時の自動ステージ同期フラグ
    bool autoSyncWithScene_ = true;
    void SyncWithActiveScene();
};
