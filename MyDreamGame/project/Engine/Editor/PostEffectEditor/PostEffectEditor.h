#pragma once
#include <string>
#include <vector>
#include <functional>
#include "Renderer/DirectXCommon/DirectXCommon.h"

#ifdef USE_IMGUI
#endif // USE_IMGUI

/// <summary>
/// ポストエフェクトで選択可能なシェーダータイプ
/// </summary>
enum class PostEffectShaderType {
    Grayscale,  // グレースケール
    Sepia,      // セピア調
    Vignette,   // ビネット（周辺減光）
    Blur,       // ボックス / ガウシアンブラー
    RadialBlur, // 放射状ブラー
    Dissolve,   // ディゾルブ遷移
    Noise,      // ノイズ合成
    Iris,       // アイリスイン / アウトマスク
    Letterbox,  // 上下黒帯（レターボックス）
    Composite,  // 複数効果の統合コンポジット
    Count       // 定義数
};

/// <summary>
/// 1つのポストエフェクト設定単位を保持する構造体
/// </summary>
struct PostEffectItem {
    // エディタ上で識別するためのエフェクト名
    std::string name = "PostEffect";
    // このポストエフェクト全体を有効にするかどうか
    bool enabled = true;
    // 使用するポストエフェクトシェーダーの種類
    PostEffectShaderType shaderType = PostEffectShaderType::Sepia;

    // 複合ポストエフェクト描画用の各種パラメータ
    DirectXCommon::CompositeParams params{};

    PostEffectItem(const std::string& n = "PostEffect", PostEffectShaderType type = PostEffectShaderType::Sepia);
};

/// <summary>
/// 画面全体のポストエフェクト構成を編集・保存し、DirectXCommonへ反映するエディタクラス
/// </summary>
class PostEffectEditor {
public:
    PostEffectEditor();
    ~PostEffectEditor() = default;

    /// <summary>
    /// PostEffectディレクトリの設定ファイルをスキャンし、既定設定の読込または初期保存を行う
    /// </summary>
    void Initialize();

    /// <summary>
    /// ステータスメッセージのタイマーを更新し、有効なエフェクトをDirectXCommonへ適用する
    /// </summary>
    /// <param name="deltaTime">フレーム経過時間（秒）</param>
    void Update(float deltaTime);

    /// <summary>
    /// 現在有効なポストエフェクトのパラメータをDirectXCommonのコンポジットバッファへ反映する
    /// </summary>
    void ApplyToDirectXCommon();

#ifdef USE_IMGUI
    // --- UI描画 ---

    /// <summary>
    /// ヒエラルキーウィンドウ内にポストエフェクト一覧を描画する
    /// </summary>
    void DrawHierarchy();

    /// <summary>
    /// ポストエフェクト編集ウィンドウ内のパラメータ編集UIを描画する
    /// </summary>
    /// <param name="pOpen">ウィンドウ開閉フラグへのポインタ（非所有、nullptr可）</param>
    void DrawUI(bool* pOpen = nullptr);
#endif // USE_IMGUI

    // --- ポストエフェクトの追加・複製・削除 ---

    /// <summary>
    /// 新しいポストエフェクト項目を追加する
    /// </summary>
    /// <param name="name">エフェクト名（空文字時は連番名を自動生成）</param>
    void AddPostEffect(const std::string& name = "");

    /// <summary>
    /// 指定インデックスのポストエフェクト項目を複製して追加する
    /// </summary>
    void DuplicatePostEffect(int index);

    /// <summary>
    /// 指定インデックスのポストエフェクト項目を削除する
    /// </summary>
    void RemovePostEffect(int index);

    /// <summary>
    /// すべてのポストエフェクト項目をクリアする
    /// </summary>
    void ClearAll();

    // --- ファイル保存・読込・走査 ---

    /// <summary>
    /// 現在のポストエフェクト構成をJSONファイルへ保存する
    /// </summary>
    /// <param name="filePath">保存先パス（空文字時は現在のファイルパスを使用）</param>
    /// <returns>保存に成功した場合はtrue</returns>
    bool SaveToFile(const std::string& filePath = "");

    /// <summary>
    /// JSONファイルからポストエフェクト構成を読み込む
    /// </summary>
    /// <param name="filePath">読み込み元パス（空文字時は現在のファイルパスを使用）</param>
    /// <returns>読み込みに成功した場合はtrue</returns>
    bool LoadFromFile(const std::string& filePath = "");

    /// <summary>
    /// 指定されたポストエフェクトJSONファイルを削除する
    /// </summary>
    /// <param name="filePath">削除対象のパス（空文字時は現在のファイルパスを使用）</param>
    /// <returns>削除に成功した場合はtrue</returns>
    bool DeleteFile(const std::string& filePath = "");

    /// <summary>
    /// PostEffectディレクトリ内のJSON設定ファイル一覧を再スキャンする
    /// </summary>
    void ScanPostEffectFiles();

    /// <summary>
    /// ファイル名またはパスをPostEffectディレクトリ基準のフルパスへ解決する
    /// </summary>
    std::string ResolveFilePath(const std::string& fileNameOrPath) const;
    const std::string& GetCurrentFilePath() const { return currentFilePath_; }
    void SetCurrentFilePath(const std::string& path);
    std::string GetCurrentFileName() const;
    static std::string StripJsonExtension(const std::string& filename);

    // --- アクセサ ---
    int GetSelectedPostEffectIndex() const { return selectedPostEffectIndex_; }
    void SetSelectedPostEffectIndex(int idx);
    PostEffectItem* GetSelectedPostEffect();
    const PostEffectItem* GetSelectedPostEffect() const;

    const std::vector<PostEffectItem>& GetPostEffects() const { return postEffects_; }
    std::vector<PostEffectItem>& GetPostEffects() { return postEffects_; }

    const std::string& GetStatusMessage() const { return statusMessage_; }
    void SetStatusMessage(const std::string& msg, float duration = 3.0f) {
        statusMessage_ = msg;
        statusMessageTimer_ = duration;
    }

    bool IsShouldFocusWindow() const { return shouldFocusWindow_; }
    void SetShouldFocusWindow(bool f) { shouldFocusWindow_ = f; }
    void SetOnSelectCallback(std::function<void()> cb) { onSelectCallback_ = cb; }
    void SetOnFileChangedCallback(std::function<void()> cb) { onFileChangedCallback_ = cb; }

private:
    // 次の描画フレームで編集ウィンドウへフォーカスを移すための要求フラグ
    bool shouldFocusWindow_ = false;
    // ヒエラルキー上でポストエフェクトを選択した際に呼ばれるコールバック
    std::function<void()> onSelectCallback_;
    // 設定ファイルの読込・削除などファイル変更時に呼ばれるコールバック
    std::function<void()> onFileChangedCallback_;
    // 登録されているポストエフェクト項目のリスト
    std::vector<PostEffectItem> postEffects_;
    // 現在選択中のポストエフェクトインデックス
    int selectedPostEffectIndex_ = 0;

    // --- ファイル管理 ---
    // 現在読み書き対象としているポストエフェクトJSONパス
    std::string currentFilePath_ = "resources/json/shared/PostEffect/post_effect_config.json";
    // PostEffectディレクトリ内で検出されたJSONファイル一覧
    std::vector<std::string> availableFiles_;
    // UI上の保存ファイル名入力バッファ
    char saveFileNameBuf_[128] = "post_effect_config.json";
    // ファイル選択コンボボックスの現在選択インデックス（未選択時は-1）
    int selectedFileComboIdx_ = -1;

    // 操作結果通知用のステータスメッセージ
    std::string statusMessage_ = "";
    // ステータスメッセージの残り表示時間（秒）
    float statusMessageTimer_ = 0.0f;
};
