#pragma once
#ifdef USE_IMGUI
#include "Core/Utility/Structs.h"

class EditorManager;
class EditorHierarchy;
class EditorCommandManager;
class SceneManager;
class ModelCommon;
class GameCamera;
class DebugCamera;

/// <summary>
/// 選択中オブジェクトのプロパティやグローバル設定を表示・編集するインスペクターウィンドウクラス
/// </summary>
class EditorInspector {
public:
    EditorInspector() = default;
    ~EditorInspector() = default;

    /// <summary>
    /// 現在の編集モードや選択対象に応じたインスペクターUIを描画する
    /// </summary>
    /// <param name="pOpen">ウィンドウ表示状態フラグへのポインタ（非所有、nullptr時は描画しない）</param>
    /// <param name="editorManager">EditorManagerへのポインタ（非所有）</param>
    /// <param name="sceneManager">SceneManagerへのポインタ（非所有）</param>
    /// <param name="modelCommon">ModelCommonへのポインタ（非所有）</param>
    /// <param name="gameCamera">ゲームカメラへのポインタ（非所有）</param>
    /// <param name="debugCamera">デバッグカメラへのポインタ（非所有）</param>
    void Draw(bool* pOpen, EditorManager* editorManager, SceneManager* sceneManager,
              ModelCommon* modelCommon, GameCamera* gameCamera, DebugCamera* debugCamera);

private:
    /// <summary>
    /// タイムライン上で選択されているリプレイ入力ブロックのプロパティを描画する
    /// </summary>
    void DrawReplayNodeProperties(EditorManager* em);

    /// <summary>
    /// リプレイモード時のグローバル設定（レベル自動進化・物理A*チェック等）を描画する
    /// </summary>
    void DrawReplayGlobalSettings(EditorManager* em, SceneManager* sceneManager);

    /// <summary>
    /// エンジン全体の表示・アウトライン・ライティング・カメラ設定を描画する
    /// </summary>
    void DrawGlobalSettings(EditorManager* em, SceneManager* sceneManager, ModelCommon* modelCommon, GameCamera* gameCamera, DebugCamera* debugCamera);

    /// <summary>
    /// デバッグカメラおよびゲームカメラの設定UIを描画する
    /// </summary>
    void DrawCameraSettings(EditorManager* em, GameCamera* gameCamera, DebugCamera* debugCamera);
};
#endif // USE_IMGUI
