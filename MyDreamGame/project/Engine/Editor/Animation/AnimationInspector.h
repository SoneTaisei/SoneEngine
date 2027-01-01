#pragma once
#ifdef USE_IMGUI

class SceneManager;
class AnimationEditorContext;

/// <summary>
/// アニメーションエディターのインスペクターパネル（SRT数値編集・クリップ設定等）を描画するクラス
/// </summary>
class AnimationInspector {
public:
    AnimationInspector();
    ~AnimationInspector() = default;

    /// <summary>
    /// インスペクターの状態を初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// ボーンSRT設定およびアニメーション全体設定のImGui UIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有）</param>
    /// <param name="context">アニメーション編集コンテキスト（非所有）</param>
    void DrawInspectorUI(SceneManager* sceneManager, AnimationEditorContext* context);
};
#endif // USE_IMGUI
