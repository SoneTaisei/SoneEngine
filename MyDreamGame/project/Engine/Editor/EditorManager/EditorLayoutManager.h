#pragma once
#ifdef USE_IMGUI
#include <imgui.h>
#include <string>
#include <vector>

/// <summary>
/// ImGuiドッキングレイアウトのプリセット保存・適用・スタイル管理を行うクラス
/// </summary>
class EditorLayoutManager {
public:
    /// <summary>
    /// ウィンドウ配置(INIデータ)と各ウィンドウの表示状態フラグをまとめたプリセット構造体
    /// </summary>
    struct WindowLayoutPreset {
        // プリセット名
        std::string name;
        // ImGuiのウィンドウ配置INIデータ文字列
        std::string iniData;
        // インスペクター表示フラグ
        bool showInspector = true;
        // ヒエラルキー表示フラグ
        bool showHierarchy = true;
        // ゲームビュー表示フラグ
        bool showGameView = true;
        // ポストエフェクトウィンドウ表示フラグ
        bool showPostEffect = true;
        // フェードエディター表示フラグ
        bool showFadeEditor = false;
        // マップチップ画面表示フラグ
        bool showMapEditor = true;
        // マップ設定ウィンドウ表示フラグ
        bool showMapSettings = true;
        // リプレイエディター表示フラグ
        bool showReplayEditor = true;
        // アニメーションエディター表示フラグ
        bool showAnimEditor = true;
        // ライトエディター表示フラグ
        bool showLightEditor = true;
        // スポットライトパネル表示フラグ
        bool showSpotLightPanel = true;
        // 3Dモデル配置ビュー表示フラグ
        bool showModelPlacement = true;
        // 3Dモデルパレット表示フラグ
        bool showModelPalette = true;
        // スプライトアニメーション表示フラグ
        bool showSpriteAnimation = true;
    };

    EditorLayoutManager() = default;
    ~EditorLayoutManager() = default;

    /// <summary>
    /// レイアウトプリセット保存ディレクトリを走査して一覧を更新する
    /// </summary>
    void ScanLayoutPresets();

    /// <summary>
    /// 現在のドッキングレイアウトとウィンドウ表示状態をプリセットとして保存する
    /// </summary>
    void SaveLayoutPreset(const std::string &name);

    /// <summary>
    /// 指定した名前のレイアウトプリセットを適用する
    /// </summary>
    /// <returns>該当プリセットが見つかり適用できた場合はtrue</returns>
    bool ApplyLayoutPreset(const std::string &name);

    /// <summary>
    /// 指定した名前のレイアウトプリセットを削除する
    /// </summary>
    /// <returns>削除に成功した場合はtrue</returns>
    bool DeleteLayoutPreset(const std::string &name);

    /// <summary>
    /// レイアウトプリセットを指定ファイルパスへエクスポートする
    /// </summary>
    bool ExportLayoutPresetToFile(const std::string &name, const std::string &filePath);

    /// <summary>
    /// 外部JSONファイルからレイアウトプリセットをインポートする
    /// </summary>
    bool ImportLayoutPresetFromFile(const std::string &filePath);

    /// <summary>
    /// 標準のドッキングレイアウトを構築して適用する
    /// </summary>
    /// <param name="explicitDockspaceId">対象のDockSpace ID（0の場合はメインビューポートから取得）</param>
    void ApplyDefaultLayout(ImGuiID explicitDockspaceId = 0);

    /// <summary>
    /// エディター全体のImGuiカラー・丸みスタイルを設定する
    /// </summary>
    void ApplyStyle();

    /// <summary>
    /// 新規レイアウトプリセット名入力用のモーダルUIを描画する
    /// </summary>
    /// <param name="pOpen">モーダルの開閉状態フラグへのポインタ（非所有）</param>
    void DrawSavePresetModal(bool *pOpen);

    WindowLayoutPreset& GetVisibility() { return visibility_; }
    const WindowLayoutPreset& GetVisibility() const { return visibility_; }




    const std::vector<WindowLayoutPreset> &GetLayoutPresets() const { return layoutPresets_; }
    bool IsShowSavePresetWindow() const { return showSavePresetWindow_; }
    void SetShowSavePresetWindow(bool show) { showSavePresetWindow_ = show; }

    const std::string &GetPresetStatusMessage() const { return presetStatusMessage_; }
    void SetPresetStatusMessage(const std::string &msg, float timer = 3.0f) {
        presetStatusMessage_ = msg;
        presetStatusMessageTimer_ = timer;
    }

private:
    // 読み込み済みのレイアウトプリセット一覧
    std::vector<WindowLayoutPreset> layoutPresets_;
    // プリセット保存ダイアログの表示フラグ
    bool showSavePresetWindow_ = false;
    // 新規プリセット名の入力バッファ
    char newPresetNameBuf_[128] = "";
    // UI通知用のステータスメッセージ文字列
    std::string presetStatusMessage_ = "";
    // ステータスメッセージの残り表示時間（秒）
    float presetStatusMessageTimer_ = 0.0f;
    // 現在の各ウィンドウ表示状態を保持する構造体
    WindowLayoutPreset visibility_;
};
#endif // USE_IMGUI