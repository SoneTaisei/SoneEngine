#pragma once
#ifdef USE_IMGUI
#include <d3d12.h>
#include <imgui.h>
#include "Core/Utility/Vector3.h"
#include "Core/Utility/Matrix4x4.h"
#include "Core/Utility/Quaternion.h"
#include "Graphics/Camera.h"

class SceneManager;
class AnimationEditorContext;

/// <summary>
/// アニメーションエディターの3Dプレビュービューポートおよびボーン操作ギズモを描画するクラス
/// </summary>
class AnimationEditorViewport {
public:
    AnimationEditorViewport();
    ~AnimationEditorViewport() = default;

    /// <summary>
    /// ビューポートの状態を初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// 3Dプレビュー・グリッド・ボーンオーバーレイ・操作ギズモを描画する
    /// </summary>
    /// <param name="sceneManager">シーンマネージャ（非所有）</param>
    /// <param name="activeCamera">アクティブカメラへのポインタのポインタ（非所有）</param>
    /// <param name="renderTextureSrvHandle">シーン描画結果テクスチャのGPUハンドル</param>
    /// <param name="context">アニメーション編集コンテキスト（非所有）</param>
    void DrawMainView(SceneManager* sceneManager, Camera** activeCamera, D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle, AnimationEditorContext* context);

private:
    /// <summary>
    /// 3D空間上の基準グリッド線をスクリーン投影して描画する
    /// </summary>
    void DrawViewportGrid(const Matrix4x4& viewProjectionMatrix, ImVec2 vpPos, ImVec2 vpSize);

    /// <summary>
    /// 右上にカメラ向き表示と軸スナップ用のオリエンテーションギズモを描画する
    /// </summary>
    void DrawCameraOrientationGizmo(Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize);

    /// <summary>
    /// スケルトンのジョイント位置・ボーン接続線をビューポート上にオーバーレイ描画する
    /// </summary>
    void DrawSkeletonJointsOverlay(SceneManager* sceneManager, Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize, AnimationEditorContext* context);

    /// <summary>
    /// 選択中ボーンを移動・回転・拡縮するための3軸操作ギズモを描画・処理する
    /// </summary>
    void DrawBoneTransformGizmo(SceneManager* sceneManager, Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize, AnimationEditorContext* context);

    // --- カメラ軸スナップの線形補間用変数 ---

    // カメラの軸スナップ補間を実行中かどうかのフラグ
    bool isCameraSnapLerping_ = false;
    // スナップ補間の経過時間（秒）
    float cameraSnapLerpTimer_ = 0.0f;
    // スナップ補間に要する総時間（秒）
    float cameraSnapLerpDuration_ = 0.25f;
    // 補間開始時のカメラ回転角（ラジアン）
    Vector3 cameraSnapStartRot_ = {};
    // 補間終了時のカメラ回転角（ラジアン）
    Vector3 cameraSnapEndRot_ = {};
    // 補間開始時のカメラ座標（ワールド座標）
    Vector3 cameraSnapStartPos_ = {};
    // 補間終了時のカメラ座標（ワールド座標）
    Vector3 cameraSnapEndPos_ = {};

    // --- ギズモドラッグ状態 ---

    // アクティブなギズモ軸（-1: なし, 0: X, 1: Y, 2: Z, 3: 中心/全軸）
    int animGizmoActiveAxis_ = -1;
    // マウスカーソルがギズモ上に重なっているかどうかのフラグ
    bool isHoveringAnimGizmo_ = false;
    // ギズモをドラッグ操作中かどうかのフラグ
    bool isDraggingAnimGizmo_ = false;
    // ギズモドラッグ開始時のマウス位置（スクリーン座標、px）
    ImVec2 animGizmoDragStartMouse_ = {};
    // ギズモドラッグ開始時のボーンローカル平行移動量
    Vector3 animGizmoStartTranslate_ = {};
    // ギズモドラッグ開始時のボーンローカル回転クォータニオン
    Quaternion animGizmoStartRotate_ = {};
    // ギズモドラッグ開始時のボーンローカルスケール
    Vector3 animGizmoStartScale_ = { 1.0f, 1.0f, 1.0f };
};
#endif // USE_IMGUI
