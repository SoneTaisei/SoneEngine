#pragma once
#ifdef USE_IMGUI

class SceneManager;
class GPUParticleEditorContext;

/// <summary>
/// 選択中のGPUパーティクルエミッターに対するパラメータ編集UIを描画するクラス
/// </summary>
class GPUParticleInspector {
public:
    GPUParticleInspector() = default;
    ~GPUParticleInspector() = default;

    /// <summary>
    /// インスペクターを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// 選択中エミッターの各設定セクションUIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <param name="context">エディタコンテキスト（非所有、nullptr時は描画しない）</param>
    void DrawInspectorUI(SceneManager* sceneManager, GPUParticleEditorContext* context);

private:
    /// <summary>
    /// 描画タイプ・モデル・テクスチャ・シェーダー等のレンダラー設定UIを描画する
    /// </summary>
    void DrawRendererSection(GPUParticleEditorContext* context, SceneManager* sceneManager);

    /// <summary>
    /// 発生レート・バースト・寿命等の発生設定UIを描画する
    /// </summary>
    void DrawSpawnSection(GPUParticleEditorContext* context);

    /// <summary>
    /// エミッター発生形状パラメータのUIを描画する
    /// </summary>
    void DrawShapeSection(GPUParticleEditorContext* context);

    /// <summary>
    /// 初速・重力・減衰等の物理運動設定UIを描画する
    /// </summary>
    void DrawPhysicsSection(GPUParticleEditorContext* context);

    /// <summary>
    /// パーティクルのサイズ・回転変化設定UIを描画する
    /// </summary>
    void DrawTransformSection(GPUParticleEditorContext* context);

    /// <summary>
    /// パーティクルのカラーおよびアルファ変化設定UIを描画する
    /// </summary>
    void DrawColorSection(GPUParticleEditorContext* context);
};
#endif // USE_IMGUI
