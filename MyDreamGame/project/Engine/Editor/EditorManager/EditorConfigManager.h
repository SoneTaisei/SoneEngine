#pragma once
#ifdef USE_IMGUI

class ModelCommon;
class IScene;
class SceneManager;
class GameCamera;
class DebugCamera;
class EditorManager;

/// <summary>
/// エディター設定・ライティング設定・マップ初期状態の保存と復元を管理するクラス
/// </summary>
class EditorConfigManager {
public:
    EditorConfigManager() = default;
    ~EditorConfigManager() = default;

    /// <summary>
    /// 現在のシーン種別・各ウィンドウ開閉状態・各エディター参照ファイルパスをJSONへ保存する
    /// </summary>
    /// <param name="editor">設定取得元のEditorManager（非所有、nullptr時は何もしない）</param>
    void SaveSceneConfig(EditorManager *editor);

    /// <summary>
    /// ローカルJSONからエディター設定とウィンドウ表示状態を読み込み復元する
    /// </summary>
    /// <param name="editor">復元先のEditorManager（非所有、nullptr時は何もしない）</param>
    void LoadSceneConfig(EditorManager *editor);

    /// <summary>
    /// ライティング設定をJSONファイルへ保存する
    /// </summary>
    void SaveLightingConfig(ModelCommon *modelCommon, EditorManager *editor);

    /// <summary>
    /// ライティング設定をJSONファイルから読み込む
    /// </summary>
    void LoadLightingConfig(ModelCommon *modelCommon, EditorManager *editor);

    /// <summary>
    /// 指定シーンに対応する3D配置モデルデータを読み込む
    /// </summary>
    void LoadPlacedModelsForScene(IScene *scene);

    /// <summary>
    /// エディター起動時のマップ・GIF・配置モデル読み込みとカメラ位置同期を行う
    /// </summary>
    void InitializeMapOnStart(EditorManager *editor, SceneManager *sceneManager, GameCamera *gameCamera, DebugCamera *debugCamera);

    /// <summary>
    /// シーンリセットやプレイ停止時に一時保存したマップ・配置状態を復元する
    /// </summary>
    void RestoreMapOnReset(EditorManager *editor, SceneManager *sceneManager, GameCamera *gameCamera, DebugCamera *debugCamera);
};
#endif // USE_IMGUI