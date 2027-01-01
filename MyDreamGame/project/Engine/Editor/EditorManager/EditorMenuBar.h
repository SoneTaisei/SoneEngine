#pragma once
#ifdef USE_IMGUI

class EditorManager;
class SceneManager;
class ModelCommon;
class GameCamera;
class DebugCamera;

/// <summary>
/// エディター上部のメインメニューバーとDockSpaceの構築を担当するクラス
/// </summary>
class EditorMenuBar {
public:
    EditorMenuBar() = default;
    ~EditorMenuBar() = default;

    /// <summary>
    /// メインメニューバー（再生・停止・シーン切替・ウィンドウ表示・レイアウト管理等）を描画する
    /// </summary>
    /// <param name="editorManager">EditorManagerへのポインタ（非所有）</param>
    /// <param name="sceneManager">SceneManagerへのポインタ（非所有）</param>
    /// <param name="modelCommon">ModelCommonへのポインタ（非所有）</param>
    /// <param name="gameCamera">ゲームカメラへのポインタ（非所有）</param>
    /// <param name="debugCamera">デバッグカメラへのポインタ（非所有）</param>
    void Draw(EditorManager* editorManager, SceneManager* sceneManager, ModelCommon* modelCommon,
              GameCamera* gameCamera, DebugCamera* debugCamera);

    /// <summary>
    /// メインビューポート全体を覆うDockSpaceを構築し、初回時は標準レイアウトを適用する
    /// </summary>
    /// <param name="editorManager">EditorManagerへのポインタ（非所有）</param>
    void SetupDockspace(EditorManager* editorManager);
};
#endif // USE_IMGUI
