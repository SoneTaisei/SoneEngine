#pragma once
#ifdef USE_IMGUI
#include <d3d12.h>
#include <memory>
#include "Graphics/Camera.h"
#include "GPUParticleEditorContext.h"
#include "GPUParticleEditorViewport.h"
#include "GPUParticleInspector.h"
#include "GPUParticleTimeline.h"

class SceneManager;
class ParticleCommon;
class ModelManager;

/// <summary>
/// GPUパーティクルの編集・プレビュー・タイムラインUIを統括するエディタクラス
/// </summary>
class GPUParticleEditor {
public:
    GPUParticleEditor();
    ~GPUParticleEditor() = default;

    /// <summary>
    /// 各サブコンポーネントとGPUパーティクルシステムを初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有、nullptr不可）</param>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// 再生速度を乗算した経過時間でパーティクルシステムを更新する
    /// </summary>
    /// <param name="deltaTime">フレーム経過時間（秒）</param>
    void Update(float deltaTime);

    /// <summary>
    /// 編集中のGPUパーティクルシステムを描画する
    /// </summary>
    /// <param name="commandList">描画先コマンドリスト（非所有）</param>
    /// <param name="viewProjection">ビュー射影行列</param>
    /// <param name="cameraMatrix">カメラのワールド行列</param>
    /// <param name="particleCommon">パーティクル共通描画リソース（非所有）</param>
    /// <param name="modelManager">モデルマネージャ（非所有）</param>
    void Draw(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjection, const Matrix4x4& cameraMatrix, ParticleCommon* particleCommon, ModelManager* modelManager);

    // --- UI描画 ---

    /// <summary>
    /// プレビュー用メインビューポートウィンドウを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <param name="activeCamera">操作対象のアクティブカメラポインタへの参照（非所有、nullptr可）</param>
    /// <param name="renderTextureSrvHandle">プレビュー描画結果のSRVハンドル</param>
    void DrawMainView(SceneManager* sceneManager, Camera** activeCamera, D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle);

    /// <summary>
    /// 選択中エミッターのインスペクターUIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    void DrawInspectorUI(SceneManager* sceneManager);

    /// <summary>
    /// タイムラインおよびエミッター階層UIを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    void DrawTimelineUI(SceneManager* sceneManager);

    // --- 状態管理 ---
    bool IsHovered() const;
    void SetHovered(bool hovered);
    bool& GetShowEditor();
    void SetShowEditor(bool show);
    bool IsParticleScenePushed() const;
    void SetParticleScenePushed(bool pushed);

    // --- サブコンポーネントアクセサ ---
    GPUParticleEditorContext* GetContext() { return context_.get(); }
    GPUParticleEditorViewport* GetViewport() { return viewport_.get(); }
    GPUParticleInspector* GetInspector() { return inspector_.get(); }
    GPUParticleTimeline* GetTimeline() { return timeline_.get(); }

private:
    // エディタ状態・アセット・Undo履歴を保持するコンテキスト
    std::unique_ptr<GPUParticleEditorContext> context_;
    // プレビュー表示・ギズモ操作を担うビューポート
    std::unique_ptr<GPUParticleEditorViewport> viewport_;
    // エミッターパラメータ編集UIを担うインスペクター
    std::unique_ptr<GPUParticleInspector> inspector_;
    // ファイルI/Oと時間軸表示を担うタイムライン
    std::unique_ptr<GPUParticleTimeline> timeline_;
};
#endif // USE_IMGUI
