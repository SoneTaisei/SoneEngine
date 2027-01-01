#pragma once
#ifdef USE_IMGUI
#include <d3d12.h>
#include <imgui.h>
#include "Graphics/Camera.h"

class SceneManager;
class GPUParticleEditorContext;

/// <summary>
/// GPUパーティクルエディタのプレビュー表示・HUD・発生形状ギズモ・カメラ操作を担当するクラス
/// </summary>
class GPUParticleEditorViewport {
public:
    GPUParticleEditorViewport() = default;
    ~GPUParticleEditorViewport() = default;

    /// <summary>
    /// ビューポート内部状態（カメラスナップ補間状態など）を初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// プレビュー画像、上部再生HUD、統計HUD、各種ギズモを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有、現在未使用）</param>
    /// <param name="activeCamera">操作対象のアクティブカメラポインタへの参照（非所有、nullptr可）</param>
    /// <param name="renderTextureSrvHandle">プレビュー描画結果のSRVハンドル</param>
    /// <param name="context">エディタコンテキスト（非所有、nullptr時は描画しない）</param>
    void DrawMainView(SceneManager* sceneManager, Camera** activeCamera, D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle, GPUParticleEditorContext* context);

    /// <summary>
    /// カメラの位置と回転を初期視点 (0, 0, -10) へリセットする
    /// </summary>
    /// <param name="cam">リセット対象のカメラ（非所有、nullptr時は何もしない）</param>
    void ResetCamera(Camera* cam);

private:
    /// <summary>
    /// ビューポート上部の再生操作・ファイル選択HUDを描画する
    /// </summary>
    void DrawHUD(GPUParticleEditorContext* context, Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize);

    /// <summary>
    /// ビューポート右上のパーティクル統計情報HUDを描画する
    /// </summary>
    void DrawStatsHUD(GPUParticleEditorContext* context, ImVec2 vpPos, ImVec2 vpSize);

    /// <summary>
    /// 選択中エミッターの発生形状ワイヤーフレームギズモをスクリーン上に描画する
    /// </summary>
    void DrawShapeGizmo(Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize, GPUParticleEditorContext* context);

    /// <summary>
    /// カメラの向き表示および軸スナップボタンギズモを描画する
    /// </summary>
    void DrawCameraOrientationGizmo(Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize);

private:
    // カメラの軸スナップ補間アニメーション中かどうか
    bool isCameraSnapLerping_ = false;
    // カメラスナップ補間の経過時間（秒）
    float cameraSnapLerpTimer_ = 0.0f;
    // カメラスナップ補間の総所要時間（秒）
    float cameraSnapLerpDuration_ = 0.25f;
    // カメラスナップ開始時のオイラー角（ラジアン）
    Vector3 cameraSnapStartRot_ = { 0.0f, 0.0f, 0.0f };
    // カメラスナップ目標のオイラー角（ラジアン）
    Vector3 cameraSnapEndRot_ = { 0.0f, 0.0f, 0.0f };
    // カメラスナップ開始時のワールド座標
    Vector3 cameraSnapStartPos_ = { 0.0f, 0.0f, 0.0f };
    // カメラスナップ目標のワールド座標
    Vector3 cameraSnapEndPos_ = { 0.0f, 0.0f, 0.0f };
};
#endif // USE_IMGUI
