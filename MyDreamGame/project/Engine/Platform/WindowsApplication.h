#pragma once

#include <memory>

// 前方宣言
class Window;
#ifdef USE_IMGUI
class EditorManager;
#endif // USE_IMGUI
class DirectXCommon;
class SpriteCommon;
class ModelCommon;
class ParticleCommon;
class SceneManager;
class GameCamera;
class DebugCamera;
class MapEditorCamera;
class Camera;
class ViewProjection;
class LightEditor;

/// <summary>
/// アプリケーション全体のライフサイクル（初期化・メインループ・終了処理）と主要システムを統括するクラス
/// </summary>
class WindowsApplication {
public:
    // 初期ウィンドウ幅（px）
    static const int kWindowWidth_ = 1280;
    // 初期ウィンドウ高さ（px）
    static const int kWindowHeight_ = 720;

public:
    WindowsApplication();
    ~WindowsApplication();

    /// <summary>
    /// ウィンドウ、DirectX12、入力、リソース、カメラ、シーン等の各システムを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// ウィンドウが閉じられるまでUpdate/Drawを繰り返すメインループを実行する
    /// </summary>
    void Run();

    /// <summary>
    /// 確保した各システム・リソースを依存関係の逆順で安全に解放する
    /// </summary>
    void Finalize();

    /// <summary>
    /// 1フレーム分の入力・カメラ・シーン・ライティング・オーディオ更新を行う
    /// </summary>
    void Update();

    /// <summary>
    /// 1フレーム分の3D描画・ポストエフェクト・2D UI描画・画面出力を行う
    /// </summary>
    void Draw();

    /// <summary>
    /// ウィンドウリサイズ・フルスクリーン切替時にスワップチェーンと各カメラ・スプライト解像度を同期する
    /// </summary>
    /// <param name="width">新しいクライアント幅（px）</param>
    /// <param name="height">新しいクライアント高さ（px）</param>
    void OnResize(int width, int height);

    /// <summary>
    /// JSON設定ファイルから前回のフルスクリーン/最大化状態を読み込み、遅延復元フラグへ反映する
    /// </summary>
    void LoadWindowConfig();

    /// <summary>
    /// 現在のフルスクリーンおよび最大化状態をJSON設定ファイルへ保存する
    /// </summary>
    void SaveWindowConfig();

    SceneManager *GetSceneManager() const { return sceneManager_.get(); }
    LightEditor *GetLightEditor() const { return lightEditor_.get(); }
#ifdef USE_IMGUI
    EditorManager *GetEditorManager() const { return editorManager_.get(); }
#endif // USE_IMGUI
    static WindowsApplication *GetInstance() { return s_Instance; }

private:
    // アプリケーションインスタンスへの静的参照（非所有、未初期化/終了後はnullptr）
    static WindowsApplication *s_Instance;

    // --- システム管理 ---
    // Win32ウィンドウ管理オブジェクト
    std::unique_ptr<Window> window_;
    // ライティング設定およびエディタ制御オブジェクト
    std::unique_ptr<LightEditor> lightEditor_;
#ifdef USE_IMGUI
    // ImGuiベースの開発用エディタ統合マネージャー
    std::unique_ptr<EditorManager> editorManager_;
#endif // USE_IMGUI
    // DirectX12基盤オブジェクト
    std::unique_ptr<DirectXCommon> dxCommon_;

    // --- 描画共通部 ---
    // スプライト描画共通リソース
    std::unique_ptr<SpriteCommon> spriteCommon_;
    // 3Dモデル描画共通リソース
    std::unique_ptr<ModelCommon> modelCommon_;
    // パーティクル描画共通リソース
    std::unique_ptr<ParticleCommon> particleCommon_;
    // メイン描画用のビュー射影行列定数バッファ
    std::unique_ptr<ViewProjection> viewProjection_;

    // --- ゲームロジック・カメラ ---
    // シーン遷移および現在シーンのマネージャー
    std::unique_ptr<SceneManager> sceneManager_;
    // 本番ゲームプレイ用カメラ
    std::unique_ptr<GameCamera> gameCamera_;
    // デバッグ操作用カメラ
    std::unique_ptr<DebugCamera> debugCamera_;
#ifdef USE_IMGUI
    // マップエディタ用の2D固定カメラ
    std::unique_ptr<MapEditorCamera> mapEditorCamera_;
#endif // USE_IMGUI

    // 現在アクティブなカメラへのポインタ（いずれかのunique_ptrから借用、非所有）
    Camera *activeCamera_ = nullptr;

    // デバッグカメラが現在アクティブか
    bool isDebugCameraActive_ = false;

#ifdef USE_IMGUI
    // ImGuiエディタUIを表示するか（F1キーで切り替え）
    bool showImGui_ = true;
#endif // USE_IMGUI

    // --- ウィンドウ状態復元用 ---
    // 起動後の経過フレーム数（2フレーム目に最大化・フルスクリーン復元を実行するためのカウンタ）
    int frameCount_ = 0;
    // 起動時に最大化状態を遅延適用するための保留フラグ
    bool pendingMaximized_ = false;
    // 起動時にフルスクリーン状態を遅延適用するための保留フラグ
    bool pendingFullscreen_ = false;
};