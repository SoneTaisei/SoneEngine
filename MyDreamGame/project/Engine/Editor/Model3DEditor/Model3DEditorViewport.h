#pragma once
#ifdef USE_IMGUI
#include <d3d12.h>
#include <imgui.h>
#include "Core/Utility/Vector3.h"
#include "Core/Utility/Matrix4x4.h"
#include "Model3DEditorContext.h"

#include <functional>
class SceneManager;
class Camera;

/// <summary>
/// 3Dモデル配置エディタのメインビューポート描画・ピッキング・ギズモ操作・D&D配置を処理するクラス
/// </summary>
class Model3DEditorViewport {
public:
    Model3DEditorViewport(Model3DEditorContext* context);
    ~Model3DEditorViewport() = default;

    /// <summary>
    /// ビューポートの内部状態を初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// 3Dモデル配置ビューポートウィンドウ、各種ギズモ、ピッキングおよびD&D入力を描画・処理する
    /// </summary>
    /// <param name="showViewport">ウィンドウの表示状態フラグ</param>
    /// <param name="sceneManager">シーンマネージャ（非所有、nullptr可）</param>
    /// <param name="activeCamera">操作対象のアクティブカメラポインタへの参照（非所有、nullptr可）</param>
    /// <param name="renderTextureSrvHandle">プレビュー描画結果のSRVハンドル</param>
    /// <param name="onActive">ウィンドウがフォーカスされた際に呼ばれるコールバック</param>
    void Draw(
        bool& showViewport,
        SceneManager* sceneManager,
        Camera** activeCamera,
        D3D12_GPU_DESCRIPTOR_HANDLE renderTextureSrvHandle,
        std::function<void()> onActive = nullptr
    );

    bool IsHovered() const { return isHovered_; }
    void SetHovered(bool hovered) { isHovered_ = hovered; }

private:
    /// <summary>
    /// ビューポート上にワールド空間の補助グリッド線を描画する
    /// </summary>
    void DrawViewportGrid(const Matrix4x4& viewProjectionMatrix, ImVec2 vpPos, ImVec2 vpSize);

    /// <summary>
    /// カメラ向き表示および軸スナップボタンギズモを描画する
    /// </summary>
    void DrawCameraOrientationGizmo(Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize);

    /// <summary>
    /// 選択中オブジェクトの移動・回転・拡縮トランスフォームギズモを描画・操作する
    /// </summary>
    void DrawTransformGizmo(Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize);

    /// <summary>
    /// ビューポート上の左クリックによる3Dオブジェクトのレイキャスト選択を処理する
    /// </summary>
    void HandleObjectPicking(Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize);

    /// <summary>
    /// パレットからの3Dモデルドラッグ＆ドロップによる新規配置を処理する
    /// </summary>
    void HandleDragAndDrop(Camera* activeCamera, ImVec2 vpPos, ImVec2 vpSize);

    /// <summary>
    /// ギズモモード切替や複製・削除・Undo/Redo等のキーボードショートカットを処理する
    /// </summary>
    void HandleKeyboardShortcuts();

    /// <summary>
    /// ビューポート上のスクリーン座標からワールド空間のレイ（始点と単位方向ベクトル）を算出する
    /// </summary>
    void GetMouseRay(Camera* activeCamera, ImVec2 mousePos, ImVec2 vpPos, ImVec2 vpSize, Vector3& outRayOrigin, Vector3& outRayDir);

private:
    // 配置オブジェクトとギズモ状態を共有するコンテキスト（非所有）
    Model3DEditorContext* context_ = nullptr;
    // マウスカーソルがビューポートウィンドウ上にあるかどうか
    bool isHovered_ = false;

    // --- ギズモドラッグ状態 ---
    // トランスフォームギズモをドラッグ操作中かどうか
    bool isDraggingGizmo_ = false;
    // ドラッグ中のギズモ軸インデックス（-1:未選択, 0:X, 1:Y, 2:Z, 3:全軸/中央）
    int gizmoActiveAxis_ = -1;
    // ギズモドラッグ開始時のマウススクリーン座標（ピクセル）
    ImVec2 gizmoDragStartMouse_ = { 0.0f, 0.0f };
    // ギズモドラッグ開始時のオブジェクト座標（ワールド座標）
    Vector3 gizmoStartTranslation_ = { 0.0f, 0.0f, 0.0f };
    // ギズモドラッグ開始時のオブジェクト回転（ラジアン）
    Vector3 gizmoStartRotation_ = { 0.0f, 0.0f, 0.0f };
    // ギズモドラッグ開始時のオブジェクトスケール
    Vector3 gizmoStartScale_ = { 1.0f, 1.0f, 1.0f };
    // ドラッグ終了時にUndo履歴へ積むためのドラッグ開始時スナップショット
    Model3DEditorContext::Model3DEditorSnapshot gizmoDragStartSnapshot_;

    // --- カメラスナップ補間アニメーション ---
    // カメラの軸スナップ補間アニメーション中かどうか
    bool isCameraSnapLerping_ = false;
    // カメラスナップ補間の経過時間（秒）
    float cameraSnapLerpTimer_ = 0.0f;
    // カメラスナップ補間の総所要時間（秒）
    float cameraSnapLerpDuration_ = 0.25f;
    // カメラスナップ開始時のカメラ回転（ラジアン）
    Vector3 cameraSnapStartRot_ = { 0.0f, 0.0f, 0.0f };
    // カメラスナップ目標のカメラ回転（ラジアン）
    Vector3 cameraSnapEndRot_ = { 0.0f, 0.0f, 0.0f };
    // カメラスナップ開始時のカメラワールド座標
    Vector3 cameraSnapStartPos_ = { 0.0f, 0.0f, 0.0f };
    // カメラスナップ目標のカメラワールド座標
    Vector3 cameraSnapEndPos_ = { 0.0f, 0.0f, 0.0f };
};
#endif // USE_IMGUI
