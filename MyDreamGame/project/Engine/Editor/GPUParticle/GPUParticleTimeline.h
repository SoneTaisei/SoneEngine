#pragma once
#ifdef USE_IMGUI

class SceneManager;
class GPUParticleEditorContext;

/// <summary>
/// GPUパーティクルのファイル操作・エミッター階層・タイムライントラックUIを描画するクラス
/// </summary>
class GPUParticleTimeline {
public:
    GPUParticleTimeline() = default;
    ~GPUParticleTimeline() = default;

    /// <summary>
    /// タイムラインUIを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// タイムライン＆エミッター階層ウィンドウを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、現在未使用）</param>
    /// <param name="context">エディタコンテキスト（非所有、nullptr時は描画しない）</param>
    void DrawTimelineUI(SceneManager* sceneManager, GPUParticleEditorContext* context);

private:
    /// <summary>
    /// エフェクト全体のファイル読込・保存および総再生時間設定UIを描画する
    /// </summary>
    void DrawFileOperations(GPUParticleEditorContext* context);

    /// <summary>
    /// 左ペインのエミッター階層リストと追加・複製・削除UIを描画する
    /// </summary>
    void DrawEmitterList(GPUParticleEditorContext* context);

    /// <summary>
    /// 右ペインの時間軸トラックと再生シークバーを描画する
    /// </summary>
    /// <param name="totalWidth">右ペインの表示幅（ピクセル）</param>
    void DrawTimelineTrack(GPUParticleEditorContext* context, float totalWidth);
};
#endif // USE_IMGUI
